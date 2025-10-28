// Copyright Epic Games, Inc. All Rights Reserved.

#include "WhisperManager.h"
#include "AudioCapture.h"
#include "Async/Async.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"

// Whisper.cpp includes
#include "whisper.h"

// Constants
static constexpr int32 WHISPER_TARGET_SAMPLE_RATE = 16000;
static constexpr int32 RING_BUFFER_SECONDS = 30;
static constexpr int32 CHUNK_SIZE_SAMPLES = WHISPER_TARGET_SAMPLE_RATE * 3; // ~3 second chunks
static constexpr float MIN_AUDIO_THRESHOLD = CHUNK_SIZE_SAMPLES; // Ensure we have one full chunk

//////////////////////////////////////////////////////////////////////////
// FWhisperWorkerThread Implementation
//////////////////////////////////////////////////////////////////////////

FWhisperWorkerThread::FWhisperWorkerThread(UWhisperManager* InManager)
	: Manager(InManager)
	, bStopRequested(false)
	, Thread(nullptr)
{
	Thread = FRunnableThread::Create(this, TEXT("WhisperWorkerThread"), 0, TPri_BelowNormal);
}

FWhisperWorkerThread::~FWhisperWorkerThread()
{
	if (Thread)
	{
		Thread->Kill(true);
		delete Thread;
		Thread = nullptr;
	}
}

bool FWhisperWorkerThread::Init()
{
	bStopRequested = false;
	return true;
}

uint32 FWhisperWorkerThread::Run()
{
	while (!bStopRequested)
	{
		if (Manager && Manager->bIsRunning)
		{
			Manager->ProcessAudioChunk();
		}
		
		// Sleep for 50ms between processing attempts
		FPlatformProcess::Sleep(0.05f);
	}
	
	return 0;
}

void FWhisperWorkerThread::Stop()
{
	bStopRequested = true;
}

void FWhisperWorkerThread::Exit()
{
	// Cleanup on thread exit
}

//////////////////////////////////////////////////////////////////////////
// UWhisperManager Implementation
//////////////////////////////////////////////////////////////////////////

UWhisperManager::UWhisperManager()
	: ActiveModel(nullptr)
	, WriteIndex(0)
	, ReadIndex(0)
	, WorkerThread(nullptr)
	, bIsRunning(false)
	, bIsInitialized(false)
	, bAutoDetectLanguage(true)
	, bVadEnabled(false)
	, VadThreshold(0.01f)
{
}

UWhisperManager::~UWhisperManager()
{
	StopTranscription();
	CleanupWorkerThread();
	CleanupAudioCapture();
	CleanupModels();
}

bool UWhisperManager::Initialize()
{
	if (bIsInitialized)
	{
		UE_LOG(LogTemp, Warning, TEXT("WhisperManager already initialized"));
		return true;
	}

	// Initialize ring buffer (30 seconds at 16kHz)
	{
		FScopeLock Lock(&RingBufferLock);
		RingBuffer.SetNumZeroed(WHISPER_TARGET_SAMPLE_RATE * RING_BUFFER_SECONDS);
		WriteIndex = 0;
		ReadIndex = 0;
	}

	bIsInitialized = true;
	UE_LOG(LogTemp, Log, TEXT("WhisperManager initialized successfully"));
	return true;
}

bool UWhisperManager::RegisterModel(EWhisperModelKind Kind, const FString& GgufPath, int32 NumThreads)
{
	if (!bIsInitialized)
	{
		EmitError(TEXT("WhisperManager not initialized. Call Initialize() first."));
		return false;
	}

	// Check if file exists
	if (!FPaths::FileExists(GgufPath))
	{
		EmitError(FString::Printf(TEXT("Model file not found: %s"), *GgufPath));
		return false;
	}

	// Check if model already registered
	if (RegisteredModels.Contains(Kind))
	{
		UE_LOG(LogTemp, Warning, TEXT("Model %d already registered, replacing..."), (int32)Kind);
		// Free existing context
		if (RegisteredModels[Kind].Context)
		{
			whisper_free(RegisteredModels[Kind].Context);
		}
	}

	// Load the model
	UE_LOG(LogTemp, Log, TEXT("Loading whisper model: %s"), *GgufPath);
	
	whisper_context_params cparams = whisper_context_default_params();
	cparams.use_gpu = false; // CPU-only for MVP
	
	whisper_context* ctx = whisper_init_from_file_with_params(TCHAR_TO_UTF8(*GgufPath), cparams);
	
	if (!ctx)
	{
		EmitError(FString::Printf(TEXT("Failed to load model: %s"), *GgufPath));
		return false;
	}

	// Store model context
	FModelContext ModelCtx;
	ModelCtx.Kind = Kind;
	ModelCtx.Path = GgufPath;
	ModelCtx.NumThreads = NumThreads;
	ModelCtx.Context = ctx;
	
	RegisteredModels.Add(Kind, ModelCtx);
	
	UE_LOG(LogTemp, Log, TEXT("Model loaded successfully: %s"), *GgufPath);
	return true;
}

bool UWhisperManager::SetActiveModel(EWhisperModelKind Kind)
{
	if (!RegisteredModels.Contains(Kind))
	{
		EmitError(FString::Printf(TEXT("Model %d not registered"), (int32)Kind));
		return false;
	}

	ActiveModel = &RegisteredModels[Kind];
	UE_LOG(LogTemp, Log, TEXT("Active model set to: %d"), (int32)Kind);
	return true;
}

bool UWhisperManager::StartTranscription(int32 DeviceIndex)
{
	if (!bIsInitialized)
	{
		EmitError(TEXT("WhisperManager not initialized"));
		return false;
	}

	if (!ActiveModel || !ActiveModel->Context)
	{
		EmitError(TEXT("No active model set. Call SetActiveModel() first."));
		return false;
	}

	if (bIsRunning)
	{
		UE_LOG(LogTemp, Warning, TEXT("Transcription already running"));
		return true;
	}

	// Initialize audio capture
	if (!AudioCapture.IsValid())
	{
		AudioCapture = TSharedPtr<Audio::FAudioCapture>(new Audio::FAudioCapture());
	}

	// Setup audio capture parameters
	Audio::FAudioCaptureDeviceParams Params;
	Params.DeviceIndex = DeviceIndex;

	// Create audio capture callback (UE 5.6 uses const void* instead of const float*)
	Audio::FOnAudioCaptureFunction CaptureCallback = [this](const void* AudioData, int32 NumFrames, int32 NumChannels, int32 SampleRate, double StreamTime, bool bOverflow)
	{
		const float* FloatData = static_cast<const float*>(AudioData);
		this->OnAudioCapture(FloatData, NumFrames, NumChannels, SampleRate);
	};

	// Open audio stream (use new API for UE 5.3+)
	if (!AudioCapture->OpenAudioCaptureStream(Params, MoveTemp(CaptureCallback), 1024))
	{
		EmitError(TEXT("Failed to open audio capture stream"));
		return false;
	}

	// Start audio stream
	if (!AudioCapture->StartStream())
	{
		EmitError(TEXT("Failed to start audio capture stream"));
		AudioCapture->CloseStream();
		return false;
	}

	// Start worker thread
	if (!WorkerThread)
	{
		WorkerThread = new FWhisperWorkerThread(this);
	}

	bIsRunning = true;
	
	// Reset read index to current write position
	{
		FScopeLock Lock(&RingBufferLock);
		ReadIndex = WriteIndex;
	}

	UE_LOG(LogTemp, Log, TEXT("Transcription started"));
	return true;
}

void UWhisperManager::StopTranscription()
{
	if (!bIsRunning)
	{
		return;
	}

	bIsRunning = false;

	// Stop audio capture
	if (AudioCapture.IsValid())
	{
		AudioCapture->StopStream();
	}

	UE_LOG(LogTemp, Log, TEXT("Transcription stopped"));
}

bool UWhisperManager::IsTranscribing() const
{
	return bIsRunning;
}

void UWhisperManager::SetLanguageAutoDetect(bool bEnable)
{
	bAutoDetectLanguage = bEnable;
	UE_LOG(LogTemp, Log, TEXT("Language auto-detect: %s"), bEnable ? TEXT("Enabled") : TEXT("Disabled"));
}

void UWhisperManager::SetVadEnabled(bool bEnable, float RmsThreshold)
{
	bVadEnabled = bEnable;
	VadThreshold = RmsThreshold;
	UE_LOG(LogTemp, Log, TEXT("VAD: %s (Threshold: %f)"), bEnable ? TEXT("Enabled") : TEXT("Disabled"), RmsThreshold);
}

void UWhisperManager::SetLanguage(const FString& LanguageCode)
{
	ForcedLanguage = LanguageCode;
	bAutoDetectLanguage = false;
	UE_LOG(LogTemp, Log, TEXT("Language set to: %s"), *LanguageCode);
}

TArray<EWhisperModelKind> UWhisperManager::GetRegisteredModels() const
{
	TArray<EWhisperModelKind> Models;
	RegisteredModels.GetKeys(Models);
	return Models;
}

EWhisperModelKind UWhisperManager::GetActiveModelKind() const
{
	return ActiveModel ? ActiveModel->Kind : EWhisperModelKind::Auto;
}

void UWhisperManager::ProcessAudioChunk()
{
	if (!bIsRunning || !ActiveModel || !ActiveModel->Context)
	{
		return;
	}

	// Check if we have enough audio data
	int64 CurrentWriteIndex;
	{
		FScopeLock Lock(&RingBufferLock);
		CurrentWriteIndex = WriteIndex;
	}

	int64 AvailableSamples = CurrentWriteIndex - ReadIndex;
	if (AvailableSamples < MIN_AUDIO_THRESHOLD)
	{
		return; // Not enough data yet
	}

	// Extract audio chunk (1 second)
	TArray<float> AudioChunk;
	AudioChunk.SetNumUninitialized(CHUNK_SIZE_SAMPLES);
	
	{
		FScopeLock Lock(&RingBufferLock);
		for (int32 i = 0; i < CHUNK_SIZE_SAMPLES; i++)
		{
			AudioChunk[i] = RingBuffer[(ReadIndex + i) % RingBuffer.Num()];
		}
		ReadIndex += CHUNK_SIZE_SAMPLES;
	}

	// Apply VAD if enabled: use max RMS over 1s sub-windows to avoid averaging out speech with trailing silence
	if (bVadEnabled)
	{
		const int32 WindowSize = WHISPER_TARGET_SAMPLE_RATE; // 1s
		float MaxRms = 0.0f;
		for (int32 start = 0; start + WindowSize <= AudioChunk.Num(); start += WindowSize)
		{
			float SumSquares = 0.0f;
			for (int32 j = 0; j < WindowSize; ++j)
			{
				const float s = AudioChunk[start + j];
				SumSquares += s * s;
			}
			const float Rms = FMath::Sqrt(SumSquares / WindowSize);
			MaxRms = FMath::Max(MaxRms, Rms);
		}
		if (MaxRms < VadThreshold)
		{
			return; // likely silence
		}
	}

	// Setup whisper parameters (quality-focused)
	whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
	wparams.n_threads = ActiveModel->NumThreads;
	wparams.single_segment = false; // allow multiple segments within a chunk
	wparams.print_realtime = false;
	wparams.print_progress = false;
	wparams.print_timestamps = false;
	wparams.print_special = false;
	wparams.no_context = true; // reduce cross-chunk repetitions
	wparams.no_timestamps = false; // enable timestamps so t0/t1 are valid
	wparams.suppress_blank = true;
	wparams.suppress_nst = true;
	wparams.no_speech_thold = 0.6f;

	// Language handling
	FTCHARToUTF8 LanguageConverter(*ForcedLanguage);
	if (bAutoDetectLanguage && ForcedLanguage.IsEmpty())
	{
		wparams.language = nullptr; // Auto-detect
	}
	else if (!ForcedLanguage.IsEmpty())
	{
		wparams.language = LanguageConverter.Get();
	}

	// Run whisper inference
	int Result = whisper_full(ActiveModel->Context, wparams, AudioChunk.GetData(), AudioChunk.Num());
	
	if (Result != 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Whisper inference failed with code: %d"), Result);
		return;
	}

	// Extract and aggregate transcription results
	const int32 NumSegments = whisper_full_n_segments(ActiveModel->Context);
	FString CombinedText;
	float FirstStartTimeSec = -1.0f;
	
	for (int32 i = 0; i < NumSegments; i++)
	{
		const char* TextUtf8 = whisper_full_get_segment_text(ActiveModel->Context, i);
		FString Text = FString(UTF8_TO_TCHAR(TextUtf8));
		Text.TrimStartAndEndInline();
		
		if (Text.IsEmpty())
		{
			continue;
		}
		// Skip obvious non-speech placeholders
		if (Text.StartsWith(TEXT("[")))
		{
			continue;
		}
		const int64 StartTime = whisper_full_get_segment_t0(ActiveModel->Context, i);
		const float StartTimeSec = StartTime / 100.0f;
		if (FirstStartTimeSec < 0.0f)
		{
			FirstStartTimeSec = StartTimeSec;
		}
		if (!CombinedText.IsEmpty())
		{
			CombinedText.AppendChar(TEXT(' '));
		}
		CombinedText.Append(Text);
	}

	if (!CombinedText.IsEmpty())
	{
		EmitPartialTranscript(CombinedText);
		EmitFinalTranscript(CombinedText, FirstStartTimeSec);
	}

	// Language detection
	if (bAutoDetectLanguage && NumSegments > 0)
	{
		// Get detected language
		int LangId = whisper_full_lang_id(ActiveModel->Context);
		const char* LangStr = whisper_lang_str(LangId);
		
		if (LangStr)
		{
			FString DetectedLang = FString(UTF8_TO_TCHAR(LangStr));
			EmitLanguageDetected(DetectedLang);
		}
	}
}

void UWhisperManager::OnAudioCapture(const float* AudioData, int32 NumFrames, int32 NumChannels, int32 SampleRate)
{
	if (!bIsRunning)
	{
		return;
	}

	// Downmix to mono and resample to 16kHz if needed
	TArray<float> MonoAudio;
	MonoAudio.Reserve(NumFrames);

	// Downmix to mono
	for (int32 i = 0; i < NumFrames; i++)
	{
		float MonoSample = 0.0f;
		for (int32 c = 0; c < NumChannels; c++)
		{
			MonoSample += AudioData[i * NumChannels + c];
		}
		MonoAudio.Add(MonoSample / FMath::Max(1, NumChannels));
	}

	// Simple resampling if needed (linear interpolation)
	if (SampleRate != WHISPER_TARGET_SAMPLE_RATE)
	{
		TArray<float> ResampledAudio;
		float ResampleRatio = (float)WHISPER_TARGET_SAMPLE_RATE / (float)SampleRate;
		int32 OutputSamples = FMath::RoundToInt32(NumFrames * ResampleRatio);
		ResampledAudio.Reserve(OutputSamples);

		for (int32 i = 0; i < OutputSamples; i++)
		{
			float SrcIndex = i / ResampleRatio;
			int32 Index0 = FMath::FloorToInt32(SrcIndex);
			int32 Index1 = FMath::Min(Index0 + 1, NumFrames - 1);
			float Frac = SrcIndex - Index0;
			
			float Sample = FMath::Lerp(MonoAudio[Index0], MonoAudio[Index1], Frac);
			ResampledAudio.Add(Sample);
		}
		
		MonoAudio = MoveTemp(ResampledAudio);
	}

	// Write to ring buffer
	{
		FScopeLock Lock(&RingBufferLock);
		for (float Sample : MonoAudio)
		{
			RingBuffer[WriteIndex % RingBuffer.Num()] = Sample;
			WriteIndex++;
		}
	}
}

void UWhisperManager::EmitPartialTranscript(const FString& Text)
{
	if (OnPartialTranscript.IsBound())
	{
		AsyncTask(ENamedThreads::GameThread, [this, Text]()
		{
			OnPartialTranscript.Broadcast(Text);
		});
	}
}

void UWhisperManager::EmitFinalTranscript(const FString& Text, float StartTime)
{
	if (OnFinalTranscript.IsBound())
	{
		AsyncTask(ENamedThreads::GameThread, [this, Text, StartTime]()
		{
			OnFinalTranscript.Broadcast(Text, StartTime);
		});
	}
}

void UWhisperManager::EmitLanguageDetected(const FString& LanguageIso)
{
	if (OnLanguageDetected.IsBound())
	{
		AsyncTask(ENamedThreads::GameThread, [this, LanguageIso]()
		{
			OnLanguageDetected.Broadcast(LanguageIso);
		});
	}
}

void UWhisperManager::EmitError(const FString& ErrorMessage)
{
	UE_LOG(LogTemp, Error, TEXT("WhisperManager Error: %s"), *ErrorMessage);
	
	if (OnError.IsBound())
	{
		AsyncTask(ENamedThreads::GameThread, [this, ErrorMessage]()
		{
			OnError.Broadcast(ErrorMessage);
		});
	}
}

void UWhisperManager::CleanupModels()
{
	for (auto& Pair : RegisteredModels)
	{
		if (Pair.Value.Context)
		{
			whisper_free(Pair.Value.Context);
			Pair.Value.Context = nullptr;
		}
	}
	RegisteredModels.Empty();
	ActiveModel = nullptr;
}

void UWhisperManager::CleanupAudioCapture()
{
	if (AudioCapture.IsValid())
	{
		AudioCapture->StopStream();
		AudioCapture->CloseStream();
		AudioCapture.Reset();
	}
}

void UWhisperManager::CleanupWorkerThread()
{
	if (WorkerThread)
	{
		WorkerThread->Stop();
		delete WorkerThread;
		WorkerThread = nullptr;
	}
}

