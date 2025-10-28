# whisper.cpp Integration

This directory contains the whisper.cpp source files for speech-to-text transcription.

## Directory Structure

```
whispercpp/
├── include/          # Header files
│   ├── whisper.h     # Main whisper API
│   ├── ggml.h        # GGML tensor library header
│   └── ggml-*.h      # Additional GGML backend headers (if needed)
└── src/              # Implementation files
    ├── whisper.cpp   # Main whisper implementation
    ├── ggml.c        # GGML implementation
    ├── ggml-alloc.c  # GGML memory allocator
    ├── ggml-quants.c # GGML quantization
    └── ggml-backend.c # GGML backend abstraction
```

## Setup Instructions

### 1. Clone whisper.cpp

```bash
git clone https://github.com/ggerganov/whisper.cpp.git /tmp/whisper.cpp
cd /tmp/whisper.cpp
```

### 2. Copy Required Files

**Headers (copy to `include/`):**
- `whisper.h`
- `ggml.h`
- `ggml-alloc.h`
- `ggml-backend.h`

**Implementation (copy to `src/`):**
- `whisper.cpp`
- `ggml.c`
- `ggml-alloc.c`
- `ggml-quants.c`
- `ggml-backend.c`

### 3. CPU-Only Build

For MVP, we're using CPU-only mode. The following files are **NOT** needed:
- CUDA backend files (`ggml-cuda.*`)
- Metal backend files (`ggml-metal.*`)
- OpenCL backend files (`ggml-opencl.*`)
- Vulkan backend files (`ggml-vulkan.*`)

### Example Copy Commands

```bash
# From the whisper.cpp repo root
PLUGIN_DIR="/Users/kerimtricic/Documents/Unreal Projects/MyProject/Plugins/WhisperRuntime/Source/ThirdParty/whispercpp"

# Copy headers
cp whisper.h "$PLUGIN_DIR/include/"
cp ggml/include/ggml.h "$PLUGIN_DIR/include/"
cp ggml/include/ggml-alloc.h "$PLUGIN_DIR/include/"
cp ggml/include/ggml-backend.h "$PLUGIN_DIR/include/"

# Copy implementation files
cp src/whisper.cpp "$PLUGIN_DIR/src/"
cp ggml/src/ggml.c "$PLUGIN_DIR/src/"
cp ggml/src/ggml-alloc.c "$PLUGIN_DIR/src/"
cp ggml/src/ggml-quants.c "$PLUGIN_DIR/src/"
cp ggml/src/ggml-backend.c "$PLUGIN_DIR/src/"
```

## Notes

- whisper.cpp version compatibility: tested with commits from 2024+
- GGML is the tensor library used by whisper.cpp
- Models (`.gguf` files) should be placed in `Content/Whisper/Models/` or `Saved/Whisper/Models/`

