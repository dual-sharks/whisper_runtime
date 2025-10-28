# WhisperRuntime Quick Start Guide

Get up and running with real-time speech-to-text in under 5 minutes!

## Step 1: Enable Plugins (30 seconds)

1. Open your Unreal Engine project
2. Go to **Edit → Plugins**
3. Search for "Audio Capture" → Enable it
4. Search for "WhisperRuntime" → Enable it
5. Restart editor when prompted

## Step 2: Download Models (2 minutes)

### Recommended Starter Model

Download **ggml-base.gguf** (~150MB):
- Visit: https://huggingface.co/ggerganov/whisper.cpp/tree/main
- Click on `ggml-base.gguf` → Download

### Place Model File

Create this folder structure in your project:
```
YourProject/
└── Saved/
    └── Whisper/
        └── Models/
            └── ggml-base.gguf  (place file here)
```

**Full path example:**
```
C:/Users/YourName/Documents/Unreal Projects/MyProject/Saved/Whisper/Models/ggml-base.gguf
```

## Step 3: Create Blueprint Setup (2 minutes)

### Option A: Game Instance (Recommended)

1. Create Blueprint class based on **GameInstance**
2. Name it `BP_WhisperGameInstance`
3. Open it and follow steps below

### Option B: Level Blueprint

1. Open your level
2. Open **Level Blueprint** (Blueprints → Open Level Blueprint)
3. Follow steps below

---

### Blueprint Implementation

#### Variables

Create these variables:
- `WhisperManager` (Type: **Whisper Manager** Object Reference)
- `ModelPath` (Type: **String**) = `"C:/YourProject/Saved/Whisper/Models/ggml-base.gguf"`

#### Event BeginPlay

```
┌─────────────────────────────────────────────────────┐
│ Event BeginPlay                                     │
└────┬────────────────────────────────────────────────┘
     │
     ├─→ Construct Object from Class
     │   ├─ Class: Whisper Manager
     │   └─ Outer: Self
     │        └─→ SET WhisperManager
     │
     ├─→ WhisperManager → Initialize
     │        │
     │        └─→ Branch (Success?)
     │             ├─ True ─→ Continue
     │             └─ False ─→ Print String "Failed to Initialize"
     │
     ├─→ WhisperManager → Register Model
     │   ├─ Kind: Base
     │   ├─ Gguf Path: GET ModelPath
     │   └─ Num Threads: 4
     │
     ├─→ WhisperManager → Set Active Model
     │   └─ Kind: Base
     │
     ├─→ WhisperManager → Set Language Auto Detect
     │   └─ Enable: TRUE
     │
     ├─→ WhisperManager → Set Vad Enabled
     │   ├─ Enable: TRUE
     │   └─ Rms Threshold: 0.01
     │
     ├─→ WhisperManager → On Partial Transcript
     │   └─ ADD EVENT → [Create Custom Event: OnPartialText]
     │
     ├─→ WhisperManager → On Final Transcript
     │   └─ ADD EVENT → [Create Custom Event: OnFinalText]
     │
     └─→ WhisperManager → Start Transcription
         └─ Device Index: -1
```

#### Event OnPartialText

```
┌─────────────────────────────────────────────────────┐
│ OnPartialText (Text: String)                        │
└────┬────────────────────────────────────────────────┘
     │
     └─→ Print String
         └─ In String: "Partial: " + Text
```

#### Event OnFinalText

```
┌─────────────────────────────────────────────────────┐
│ OnFinalText (Text: String, Start Time Sec: Float)   │
└────┬────────────────────────────────────────────────┘
     │
     └─→ Print String
         └─ In String: "Final: " + Text
```

#### Event EndPlay (Cleanup)

```
┌─────────────────────────────────────────────────────┐
│ Event EndPlay                                       │
└────┬────────────────────────────────────────────────┘
     │
     └─→ WhisperManager → Stop Transcription
```

## Step 4: Set Game Instance (If using Option A)

1. Go to **Edit → Project Settings**
2. Navigate to **Maps & Modes**
3. Set **Game Instance Class** to `BP_WhisperGameInstance`

## Step 5: Test! (30 seconds)

1. **Press Play** in the editor
2. **Speak into your microphone**
3. Watch the **Output Log** for transcriptions
4. You should see:
   ```
   Partial: Hello
   Partial: Hello world
   Final: Hello world
   ```

## Troubleshooting

### Nothing happens when I speak

**Check microphone permissions:**
- Windows: Settings → Privacy → Microphone
- Mac: System Preferences → Security & Privacy → Microphone → Allow Unreal Engine

**Check output log:**
- Window → Developer Tools → Output Log
- Look for errors starting with "WhisperManager"

**Verify model path:**
```blueprint
Print String → GET ModelPath
```
Make sure the path is correct and file exists!

### "Model file not found" error

Update your `ModelPath` variable to the FULL absolute path:

```
Windows: C:/Users/YourName/Documents/Unreal Projects/MyProject/Saved/Whisper/Models/ggml-base.gguf
Mac: /Users/YourName/Documents/Unreal Projects/MyProject/Saved/Whisper/Models/ggml-base.gguf
```

### Transcription is slow/laggy

Try these in order:
1. Increase thread count: `Register Model → Num Threads: 6`
2. Use a smaller model (ggml-tiny or ggml-small)
3. Enable VAD: `Set Vad Enabled → true`

### Microphone not detected

Try different device indices:
```blueprint
Start Transcription → Device Index: 0
Start Transcription → Device Index: 1
Start Transcription → Device Index: 2
```

## Next Steps

### Add UI Display

1. Create a **Widget Blueprint** (User Interface → Widget Blueprint)
2. Add a **Text Block** widget
3. Name it `TranscriptText`
4. In your Level Blueprint:

```blueprint
OnPartialText
├─→ Get All Widgets Of Class
│   └─ Widget Class: Your_Widget
│        └─→ Get (index 0)
│             └─→ Get TranscriptText
│                  └─→ Set Text → Text from OnPartialText
```

### Add Multiple Languages

Download additional models:
- `ggml-small.en-distilled.gguf` (English)
- `ggml-small.zh-distilled.gguf` (Chinese)

Register them:
```blueprint
Register Model
├─ Kind: Distilled EN
└─ Path: "path/to/ggml-small.en-distilled.gguf"

Register Model
├─ Kind: Distilled ZH
└─ Path: "path/to/ggml-small.zh-distilled.gguf"
```

Auto-switch on language detection:
```blueprint
OnLanguageDetected (Language Iso: String)
├─→ Branch
    ├─ Condition: Language Iso STARTS WITH "en"
    │   └─ True → Set Active Model → Distilled EN
    └─ False → Branch
        ├─ Condition: Language Iso STARTS WITH "zh"
        │   └─ True → Set Active Model → Distilled ZH
        └─ False → Set Active Model → Base
```

## Common Use Cases

### Voice Commands

```blueprint
OnFinalText
├─→ Switch on String (Text)
    ├─ "start game" → Start Game
    ├─ "open menu" → Open Menu
    ├─ "quit" → Quit Game
    └─ Default → Print "Unknown command"
```

### Subtitles

```blueprint
OnPartialText
└─→ Update Subtitle Widget → Text
```

### Voice Chat Transcription

```blueprint
OnFinalText
├─→ Send to Server → Text
└─→ Display in Chat Box → Text
```

### Accessibility

```blueprint
OnPartialText
└─→ Update Live Caption Widget → Text

OnFinalText
└─→ Add to Transcript History → Text
```

## Performance Tips

| Setting | Low-End PC | Mid-Range PC | High-End PC |
|---------|------------|--------------|-------------|
| Model | ggml-tiny | ggml-base | ggml-small |
| Threads | 2-4 | 4-6 | 6-8 |
| VAD | Enabled | Enabled | Optional |

## What's Next?

- Read the full [README.md](README.md) for advanced features
- Explore the C++ API for custom integrations
- Join the community for support and tips

---

**You're all set!** Start building amazing voice-powered experiences! 🎙️

