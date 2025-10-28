// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "HAL/ThreadSafeBool.h"
#include "WhisperManager.generated.h"

// Forward declarations
struct whisper_context;

namespace Audio
{
	class FAudioCapture;
}

/**
 * Enum for different whisper model types
 */
UENUM(BlueprintType)
enum class EWhisperModelKind : uint8
{
	Auto UMETA(DisplayName = "Auto-Detect"),
	Base UMETA(DisplayName = "Base Model"),
	DistilledEN UMETA(DisplayName = "English Distilled"),
	DistilledZH UMETA(DisplayName = "Chinese Distilled"),
	Custom UMETA(DisplayName = "Custom Model")
};

/**
 * Delegate for partial transcription results (called frequently during speech)
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWhisperPartialTranscript, const FString&, Text);

/**
 * Delegate for final transcription results (called at segment completion)
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWhisperFinalTranscript, const FString&, Text, float, StartTimeSec);

/**
 * Delegate for language detection events
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWhisperLanguageDetected, const FString&, LanguageIso);

/**
 * Delegate for transcription errors
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWhisperError, const FString&, ErrorMessage);

/**
 * Worker thread class for processing audio in the background
 */
class FWhisperWorkerThread : public FRunnable
{
public:
	FWhisperWorkerThread(class UWhisperManager* InManager);
	virtual ~FWhisperWorkerThread();

	// FRunnable interface
	virtual bool Init() override;
	virtual uint32 Run() override;
	virtual void Stop() override;
	virtual void Exit() override;

private:
	UWhisperManager* Manager;
	FThreadSafeBool bStopRequested;
	FRunnableThread* Thread;

	friend class UWhisperManager;
};

/**
 * Main Whisper Manager class for speech-to-text transcription
 * Handles model loading, audio capture, and real-time transcription
 */
UCLASS(BlueprintType, Blueprintable)
class WHISPERRUNTIME_API UWhisperManager : public UObject
{
	GENERATED_BODY()

public:
	UWhisperManager();
	virtual ~UWhisperManager();

	// Blueprint Events
	
	/** Called when a partial transcription is available (during speech) */
	UPROPERTY(BlueprintAssignable, Category = "Whisper|Events")
	FWhisperPartialTranscript OnPartialTranscript;

	/** Called when a final transcription segment is complete */
	UPROPERTY(BlueprintAssignable, Category = "Whisper|Events")
	FWhisperFinalTranscript OnFinalTranscript;

	/** Called when a language is detected from the audio */
	UPROPERTY(BlueprintAssignable, Category = "Whisper|Events")
	FWhisperLanguageDetected OnLanguageDetected;

	/** Called when an error occurs */
	UPROPERTY(BlueprintAssignable, Category = "Whisper|Events")
	FWhisperError OnError;

	// Blueprint Functions

	/**
	 * Initialize the Whisper manager
	 * @return True if initialization was successful
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	bool Initialize();

	/**
	 * Register a whisper model for use
	 * @param Kind - The type of model being registered
	 * @param GgufPath - Full path to the .gguf model file
	 * @param NumThreads - Number of threads to use for inference (default: 4)
	 * @return True if model was successfully loaded
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	bool RegisterModel(EWhisperModelKind Kind, const FString& GgufPath, int32 NumThreads = 4);

	/**
	 * Set the active model to use for transcription
	 * @param Kind - The model type to activate
	 * @return True if model was successfully activated
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	bool SetActiveModel(EWhisperModelKind Kind);

	/**
	 * Start capturing audio and transcribing
	 * @param DeviceIndex - Audio input device index (-1 for default device)
	 * @return True if transcription started successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	bool StartTranscription(int32 DeviceIndex = -1);

	/**
	 * Stop audio capture and transcription
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	void StopTranscription();

	/**
	 * Check if transcription is currently running
	 * @return True if transcription is active
	 */
	UFUNCTION(BlueprintPure, Category = "Whisper")
	bool IsTranscribing() const;

	/**
	 * Enable or disable automatic language detection
	 * When enabled, the system will try to detect the spoken language
	 * @param bEnable - True to enable auto-detection
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	void SetLanguageAutoDetect(bool bEnable);

	/**
	 * Enable or disable Voice Activity Detection (VAD)
	 * VAD helps skip silent portions of audio
	 * @param bEnable - True to enable VAD
	 * @param RmsThreshold - RMS energy threshold for voice detection (default: 0.01)
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	void SetVadEnabled(bool bEnable, float RmsThreshold = 0.01f);

	/**
	 * Set the language code for transcription
	 * @param LanguageCode - ISO language code (e.g., "en", "zh", "es")
	 */
	UFUNCTION(BlueprintCallable, Category = "Whisper")
	void SetLanguage(const FString& LanguageCode);

	/**
	 * Get list of registered model types
	 * @return Array of registered model kinds
	 */
	UFUNCTION(BlueprintPure, Category = "Whisper")
	TArray<EWhisperModelKind> GetRegisteredModels() const;

	/**
	 * Get the currently active model type
	 * @return The active model kind
	 */
	UFUNCTION(BlueprintPure, Category = "Whisper")
	EWhisperModelKind GetActiveModelKind() const;

	// Internal worker thread access
	void ProcessAudioChunk();

private:
	// Model context structure
	struct FModelContext
	{
		EWhisperModelKind Kind;
		FString Path;
		int32 NumThreads;
		whisper_context* Context;

		FModelContext()
			: Kind(EWhisperModelKind::Auto)
			, NumThreads(4)
			, Context(nullptr)
		{}
	};

	// Model management
	TMap<EWhisperModelKind, FModelContext> RegisteredModels;
	FModelContext* ActiveModel;

	// Audio capture
	TSharedPtr<Audio::FAudioCapture> AudioCapture;
	
	// Ring buffer for audio data
	FCriticalSection RingBufferLock;
	TArray<float> RingBuffer;
	int64 WriteIndex;
	int64 ReadIndex;

	// Worker thread
	FWhisperWorkerThread* WorkerThread;
	FThreadSafeBool bIsRunning;
	FThreadSafeBool bIsInitialized;

	// Configuration
	FThreadSafeBool bAutoDetectLanguage;
	FThreadSafeBool bVadEnabled;
	float VadThreshold;
	FString ForcedLanguage;

	// Audio callback
	void OnAudioCapture(const float* AudioData, int32 NumFrames, int32 NumChannels, int32 SampleRate);

	// Helper functions
	void EmitPartialTranscript(const FString& Text);
	void EmitFinalTranscript(const FString& Text, float StartTime);
	void EmitLanguageDetected(const FString& LanguageIso);
	void EmitError(const FString& ErrorMessage);

	// Cleanup
	void CleanupModels();
	void CleanupAudioCapture();
	void CleanupWorkerThread();

	friend class FWhisperWorkerThread;
};

