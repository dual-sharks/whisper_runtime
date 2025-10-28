# GGML C/C++ Compilation Issue

## Problem

The GGML C files (`ggml.c`, `ggml-alloc.c`, etc.) contain C-style implicit `void*` conversions that are **errors** in C++ mode:

```c
struct ggml_context * ctx = GGML_MALLOC(sizeof(struct ggml_context));  // Error in C++
// GGML_MALLOC returns void*, which doesn't implicitly convert to typed pointers in C++
```

These files also include C++ headers (`<vector>`, etc.), so they MUST be compiled as C++ in the Unreal Build Tool environment.

## Attempted Solutions

1. ❌ `extern "C" {}` wrapper - Fails because C files include C++ STL headers
2. ❌ Pragma directives - These are hard errors, not warnings
3. ❌ Build.cs flags - UE5 ModuleRules doesn't expose direct compiler flag control easily

## Workaround Options

### Option A: Patch GGML Files (Recommended for Production)

Add explicit casts to all problematic lines in the C files:

```c
// Before:
struct ggml_context * ctx = GGML_MALLOC(sizeof(struct ggml_context));

// After:
struct ggml_context * ctx = (struct ggml_context *)GGML_MALLOC(sizeof(struct ggml_context));
```

**Pros:** Clean, no compiler hacks needed
**Cons:** Need to maintain patches when updating whisper.cpp

### Option B: Use a Separate Build System

Compile whisper.cpp separately as a static library using CMake/Make, then link to UE:

1. Build whisper.cpp as `.a` static library
2. Link in WhisperRuntime.Build.cs using `PublicAdditionalLibraries`

**Pros:** Clean separation, proper C compilation
**Cons:** More complex build process, platform-specific

### Option C: Custom Build Tool Script

Create a pre-build script that:
1. Copies GGML C files to temp location
2. Runs sed/perl to add explicit casts
3. Includes patched files

**Pros:** Automatic, no manual patching
**Cons:** Complex, platform-specific scripts

## Current Status

The plugin will **not compile** on macOS/Linux without one of the above solutions implemented.

Windows may have similar issues with MSVC in strict mode.

## Recommended Next Steps

1. **For MVP**: Use Option B - build whisper.cpp separately as a library
2. **For Distribution**: Use Option A - maintain a small patch file

## Building as Static Library (Option B Details)

```bash
cd /path/to/whisper.cpp
mkdir build && cd build

# Configure for CPU-only static library
cmake .. \
  -DGGML_STATIC=ON \
  -DWHISPER_BUILD_TESTS=OFF \
  -DWHISPER_BUILD_EXAMPLES=OFF \
  -DGGML_CUDA=OFF \
  -DGGML_METAL=OFF

# Build
make -j8

# Output: libwhisper.a, libggml.a
```

Then in `WhisperRuntime.Build.cs`:

```csharp
string LibPath = Path.Combine(ThirdPartyPath, "lib", "Mac");
PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libwhisper.a"));
PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libggml.a"));
```

This avoids compiling C files as C++ entirely.

