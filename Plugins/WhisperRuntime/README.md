# WhisperRuntime Plugin

Real-time speech-to-text transcription for Unreal Engine 5, powered by whisper.cpp.

## Features

- ✅ **Real-time transcription** from microphone input
- ✅ **Multiple model support** (Base, Distilled EN/ZH, Custom)
- ✅ **Automatic language detection**
- ✅ **Voice Activity Detection (VAD)** to skip silence
- ✅ **Blueprint and C++ API**
- ✅ **CPU-only inference** (no GPU required for MVP)
- ✅ **Cross-platform** (Windows, Mac, Linux)

## Prerequisites

1. **Unreal Engine 5.x**
2. **Audio Capture Plugin** (enable in Edit → Plugins → Audio Capture)
3. **Whisper Models** (.gguf files) - Download from [Hugging Face](https://huggingface.co/ggerganov/whisper.cpp/tree/main)

## Quick Start

### 1. Enable Plugins

Enable these plugins in your project:
- **AudioCapture** (Built-in)
- **WhisperRuntime** (This plugin)

### 2. Download Whisper Models

Download models and place them in your project:

```
YourProject/Saved/Whisper/Models/
├── ggml-base.gguf                    # Multilingual base model (~150MB)
├── ggml-small.en-distilled.gguf      # English-optimized (~250MB)
└── ggml-small.zh-distilled.gguf      # Chinese-optimized (~250MB)
```

**Recommended models:**
- **Base**: Good for most languages, balanced speed/quality
- **Distilled models**: Faster inference for specific languages
- **Small/Medium**: Better quality but slower

Download from: https://huggingface.co/ggerganov/whisper.cpp/tree/main

### 3. Blueprint Setup

#### Basic Example

Create a Blueprint Actor/GameMode/GameInstance and add this logic:

**Event BeginPlay:**

```
1. Create WhisperManager object
   - NewObject → Class: WhisperManager → Return Value: Manager

2. Initialize Manager
   - Manager → Initialize → Return Value: Success

3. Register Models
   - Manager → RegisterModel
     - Kind: Base
     - GgufPath: "C:/YourProject/Saved/Whisper/Models/ggml-base.gguf"
     - NumThreads: 4

   - Manager → RegisterModel
     - Kind: DistilledEN
     - GgufPath: "C:/YourProject/Saved/Whisper/Models/ggml-small.en-distilled.gguf"
     - NumThreads: 6

4. Set Active Model
   - Manager → SetActiveModel
     - Kind: Base

5. Enable Features
   - Manager → SetLanguageAutoDetect → bEnable: true
   - Manager → SetVadEnabled → bEnable: true, RmsThreshold: 0.01

6. Bind Events
   - Manager → OnPartialTranscript → Add Event → [Create function: OnPartialText]
   - Manager → OnFinalTranscript → Add Event → [Create function: OnFinalText]
   - Manager → OnLanguageDetected → Add Event → [Create function: OnLanguageDetected]

7. Start Transcription
   - Manager → StartTranscription → DeviceIndex: -1 (default mic)
```

**Event Handlers:**

```blueprint
OnPartialText(Text: String)
├─ Print String → Text
└─ Update UI Text Widget → Text

OnFinalText(Text: String, StartTimeSec: Float)
├─ Print String → Text (with timestamp)
└─ Save to transcript log

OnLanguageDetected(LanguageIso: String)
├─ Print String → "Detected Language: " + LanguageIso
└─ Switch Model Based on Language
    ├─ If LanguageIso starts with "en" → SetActiveModel(DistilledEN)
    ├─ If LanguageIso starts with "zh" → SetActiveModel(DistilledZH)
    └─ Else → SetActiveModel(Base)
```

### 4. Stop Transcription

```blueprint
Event EndPlay / Custom Event
└─ Manager → StopTranscription
```

## C++ Example

```cpp
// GameInstance.h
UPROPERTY()
UWhisperManager* WhisperManager;

// GameInstance.cpp
void UMyGameInstance::Init()
{
    Super::Init();
    
    // Create and initialize
    WhisperManager = NewObject<UWhisperManager>(this);
    WhisperManager->Initialize();
    
    // Register models
    FString SavedDir = FPaths::ProjectSavedDir() / TEXT("Whisper/Models/");
    WhisperManager->RegisterModel(EWhisperModelKind::Base, 
        SavedDir / TEXT("ggml-base.gguf"), 6);
    WhisperManager->RegisterModel(EWhisperModelKind::DistilledEN, 
        SavedDir / TEXT("ggml-small.en-distilled.gguf"), 6);
    
    // Set active model
    WhisperManager->SetActiveModel(EWhisperModelKind::Base);
    
    // Enable auto language detection
    WhisperManager->SetLanguageAutoDetect(true);
    
    // Bind events
    WhisperManager->OnPartialTranscript.AddDynamic(this, &UMyGameInstance::OnPartial);
    WhisperManager->OnFinalTranscript.AddDynamic(this, &UMyGameInstance::OnFinal);
    WhisperManager->OnLanguageDetected.AddDynamic(this, &UMyGameInstance::OnLangDetected);
    
    // Start transcription
    WhisperManager->StartTranscription();
}

void UMyGameInstance::OnPartial(const FString& Text)
{
    UE_LOG(LogTemp, Log, TEXT("Partial: %s"), *Text);
}

void UMyGameInstance::OnFinal(const FString& Text, float StartTimeSec)
{
    UE_LOG(LogTemp, Log, TEXT("Final [%.2fs]: %s"), StartTimeSec, *Text);
}

void UMyGameInstance::OnLangDetected(const FString& LanguageIso)
{
    UE_LOG(LogTemp, Log, TEXT("Detected Language: %s"), *LanguageIso);
    
    // Auto-switch to optimized model
    if (LanguageIso.StartsWith(TEXT("en")))
    {
        WhisperManager->SetActiveModel(EWhisperModelKind::DistilledEN);
    }
    else if (LanguageIso.StartsWith(TEXT("zh")))
    {
        WhisperManager->SetActiveModel(EWhisperModelKind::DistilledZH);
    }
}

void UMyGameInstance::Shutdown()
{
    if (WhisperManager)
    {
        WhisperManager->StopTranscription();
    }
    Super::Shutdown();
}
```

## API Reference

### Blueprint Functions

| Function | Description |
|----------|-------------|
| `Initialize()` | Initialize the manager (call once) |
| `RegisterModel(Kind, GgufPath, NumThreads)` | Load a whisper model |
| `SetActiveModel(Kind)` | Set which model to use for transcription |
| `StartTranscription(DeviceIndex)` | Start capturing audio and transcribing |
| `StopTranscription()` | Stop transcription |
| `IsTranscribing()` | Check if currently transcribing |
| `SetLanguageAutoDetect(bEnable)` | Enable/disable auto language detection |
| `SetVadEnabled(bEnable, RmsThreshold)` | Enable/disable voice activity detection |
| `SetLanguage(LanguageCode)` | Force a specific language (e.g., "en", "zh") |
| `GetRegisteredModels()` | Get list of loaded models |
| `GetActiveModelKind()` | Get currently active model |

### Blueprint Events

| Event | Parameters | Description |
|-------|------------|-------------|
| `OnPartialTranscript` | `Text` | Called frequently during speech (real-time) |
| `OnFinalTranscript` | `Text`, `StartTimeSec` | Called when a segment is finalized |
| `OnLanguageDetected` | `LanguageIso` | Called when language is detected |
| `OnError` | `ErrorMessage` | Called on errors |

### Model Types

| Type | Description | Use Case |
|------|-------------|----------|
| `Base` | Multilingual base model | General purpose, any language |
| `DistilledEN` | English-optimized | Fast English transcription |
| `DistilledZH` | Chinese-optimized | Fast Chinese transcription |
| `Custom` | User-defined | Custom trained models |
| `Auto` | Auto-detect | Automatically choose based on language |

## Performance Tips

### Model Selection

- **Base**: ~150MB, supports 99 languages, moderate speed
- **Small**: ~250MB, better quality, slower
- **Distilled**: Faster than Small, language-specific

### Thread Count

- **4 threads**: Good for most CPUs
- **6-8 threads**: Better on high-end CPUs
- Don't exceed physical core count

### VAD (Voice Activity Detection)

```cpp
// Enable VAD to skip silence
Manager->SetVadEnabled(true, 0.01f);
```

- Lower threshold (0.005): Captures quiet speech
- Higher threshold (0.02): Only loud speech
- Reduces CPU usage by skipping silent audio

### Chunk Size

The plugin processes audio in 1-second chunks for low latency. This is optimal for real-time use.

## Troubleshooting

### "Model file not found"

Check that your model path is absolute and correct:

```cpp
FString FullPath = FPaths::ConvertRelativePathToFull(
    FPaths::ProjectSavedDir() / TEXT("Whisper/Models/ggml-base.gguf"));
```

### "Failed to open audio capture stream"

1. Check microphone permissions (macOS/iOS)
2. Ensure AudioCapture plugin is enabled
3. Try different DeviceIndex values (0, 1, 2...)

### Poor transcription quality

1. Use a larger model (Small/Medium instead of Base)
2. Ensure good microphone quality
3. Reduce background noise
4. Increase thread count if CPU allows

### High CPU usage

1. Enable VAD: `SetVadEnabled(true, 0.01)`
2. Use distilled models (faster)
3. Reduce thread count
4. Use smaller model (Tiny/Base)

## Advanced: Model Switching

Automatically switch models based on detected language:

```cpp
WhisperManager->OnLanguageDetected.AddDynamic(this, &ThisClass::OnLangDetected);

void UMyClass::OnLangDetected(const FString& Iso)
{
    if (Iso.StartsWith(TEXT("en")))
    {
        WhisperManager->SetActiveModel(EWhisperModelKind::DistilledEN);
        UE_LOG(LogTemp, Log, TEXT("Switched to English model"));
    }
    else if (Iso.StartsWith(TEXT("zh")))
    {
        WhisperManager->SetActiveModel(EWhisperModelKind::DistilledZH);
        UE_LOG(LogTemp, Log, TEXT("Switched to Chinese model"));
    }
    else
    {
        WhisperManager->SetActiveModel(EWhisperModelKind::Base);
        UE_LOG(LogTemp, Log, TEXT("Switched to Base model"));
    }
}
```

## Future Enhancements

- [ ] GPU acceleration (CUDA, Metal)
- [ ] Faster-Whisper backend (CTranslate2)
- [ ] Streaming from files
- [ ] Multiple audio sources
- [ ] Diarization (speaker identification)
- [ ] Real-time translation
- [ ] Custom vocabulary

## License

This plugin uses whisper.cpp which is licensed under MIT. See whisper.cpp repository for details.

## Support

For issues, questions, or contributions, please visit the GitHub repository.

