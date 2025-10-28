# WhisperRuntime Build Guide

This guide covers building and compiling the WhisperRuntime plugin from source.

## Prerequisites

- **Unreal Engine 5.x** (5.0 or higher)
- **Visual Studio 2022** (Windows) or **Xcode** (Mac)
- **CMake** (optional, only if building whisper.cpp separately)
- **8GB+ RAM** (16GB recommended for compilation)

## Build Steps

### 1. Plugin is Ready to Compile

The plugin is configured to automatically compile whisper.cpp as part of the build process. No separate whisper.cpp build is required!

### 2. Initial Compilation

**Method A: Rider/Visual Studio**

1. Right-click your `.uproject` file
2. Select **Generate Visual Studio project files** (or **Generate Xcode project** on Mac)
3. Open the generated solution/workspace
4. Build the project (F7 in VS, Cmd+B in Xcode)

**Method B: Unreal Editor**

1. Open your project in Unreal Editor
2. Go to **Window → Developer Tools → Modules**
3. Find **WhisperRuntime** in the list
4. Click **Recompile**

**Method C: Command Line (Advanced)**

Windows:
```bash
cd "C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles"
RunUAT.bat BuildPlugin -Plugin="C:\YourProject\Plugins\WhisperRuntime\WhisperRuntime.uplugin" -Package="C:\Output"
```

Mac:
```bash
cd "/Users/Shared/Epic Games/UE_5.4/Engine/Build/BatchFiles"
./RunUAT.sh BuildPlugin -Plugin="/Users/YourName/YourProject/Plugins/WhisperRuntime/WhisperRuntime.uplugin" -Package="/Output"
```

### 3. First Build (Expect Long Compile Time)

The **first compilation will take 5-15 minutes** depending on your system:
- whisper.cpp: ~3-8 minutes
- GGML CPU backend: ~2-5 minutes  
- Plugin code: ~1-2 minutes

Subsequent builds are much faster (incremental compilation).

## Build Configurations

### Development (Default)

Optimized for debugging with reasonable performance:
```csharp
Target.Configuration = UnrealTargetConfiguration.Development
```

### Shipping (Release)

Maximum performance, minimal debug info:
```csharp
Target.Configuration = UnrealTargetConfiguration.Shipping
```

### Debug

Full debugging symbols, slow performance:
```csharp
Target.Configuration = UnrealTargetConfiguration.Debug
```

## Platform-Specific Notes

### Windows

**Compiler:** MSVC 2022 (v143 toolset)

**Common Issues:**
- **OpenMP not found**: Install Visual Studio with "C++ OpenMP Support" component
- **Long paths error**: Enable long paths in Windows settings
- **Out of memory**: Close other applications during compilation

**Required VS Components:**
- Desktop development with C++
- C++ OpenMP Support
- Windows SDK (latest)

### macOS

**Compiler:** Clang (Xcode Command Line Tools)

**Common Issues:**
- **OpenMP warnings**: OpenMP may not be available on Mac, this is fine (fallback to single-threaded GGML)
- **Code signing**: May need to disable or configure for development

**Setup:**
```bash
xcode-select --install
```

### Linux

**Compiler:** GCC 11+ or Clang 14+

**Common Issues:**
- **OpenMP not found**: Install `libomp-dev`
- **Audio issues**: Ensure `libasound2-dev` is installed

**Setup (Ubuntu/Debian):**
```bash
sudo apt-get update
sudo apt-get install build-essential libomp-dev libasound2-dev
```

## Troubleshooting Compilation

### Error: "whisper.h not found"

**Cause:** whisper.cpp files not properly copied to ThirdParty folder

**Fix:**
1. Verify files exist in `Source/ThirdParty/whispercpp/include/`
2. Check that `whisper.h` and `ggml.h` are present
3. Re-copy from whisper.cpp repository if needed

### Error: "multiple definition of ggml_*"

**Cause:** GGML files compiled multiple times

**Fix:**
1. Ensure only `WhisperCppWrapper.cpp` includes the `.c` and `.cpp` files
2. Do NOT include whisper source files in other `.cpp` files
3. Clean and rebuild:
   ```
   Delete: Binaries/ and Intermediate/ folders
   Regenerate project files
   ```

### Error: "unresolved external symbol whisper_init"

**Cause:** Linking issue or whisper.cpp not compiled

**Fix:**
1. Verify `WhisperCppWrapper.cpp` exists in `Private/` folder
2. Check Build.cs includes ThirdParty paths
3. Clean rebuild

### Warning: "OpenMP not supported"

**Not an error!** The plugin will work without OpenMP, just slower.

**To enable OpenMP:**
- Windows: Install OpenMP component in VS
- Linux: `sudo apt-get install libomp-dev`
- Mac: OpenMP support is limited, consider using without it

### Slow Compilation

**Tips to speed up:**
1. **Use Unity Build:**
   ```csharp
   // In Build.cs
   bUseUnityBuild = true;
   ```

2. **Incremental Linking** (Windows):
   ```csharp
   bUseFastPDB = true;
   ```

3. **Parallel Compilation:**
   - VS: Tools → Options → Projects and Solutions → Build and Run → "Maximum number of parallel projects" = CPU cores
   - Rider: Settings → Build → Parallel build = True

4. **Exclude from Unity Build** (if having issues):
   ```csharp
   // In Build.cs
   bFasterWithoutUnity = true;
   ```

## Verification

After successful build, verify:

1. **Plugin compiled:**
   ```
   Plugins/WhisperRuntime/Binaries/[Platform]/UnrealEditor-WhisperRuntime.dll (or .dylib/.so)
   ```

2. **Plugin loads in editor:**
   - Edit → Plugins → Search "Whisper" → Should show as enabled

3. **Test in Blueprint:**
   - Create WhisperManager object
   - If no errors → ✅ Build successful!

## Build Artifacts

After building, you'll find:

```
WhisperRuntime/
├── Binaries/
│   ├── Win64/UnrealEditor-WhisperRuntime.dll      # Windows
│   ├── Mac/UnrealEditor-WhisperRuntime.dylib      # macOS
│   └── Linux/UnrealEditor-WhisperRuntime.so       # Linux
└── Intermediate/
    └── Build/                                      # Temporary build files
```

**Note:** Only `Binaries/` is needed for distribution. `Intermediate/` can be deleted to save space.

## Distribution

To package your plugin for others:

1. **Clean the plugin:**
   ```
   Delete: Binaries/, Intermediate/, Saved/
   ```

2. **Include:**
   - ✅ Source/
   - ✅ Content/
   - ✅ Resources/
   - ✅ *.uplugin
   - ✅ README.md

3. **Exclude:**
   - ❌ Binaries/ (users will compile themselves)
   - ❌ Intermediate/
   - ❌ Saved/
   - ❌ .vs/, .idea/ (IDE files)

4. **Create .uplugin archive:**
   ```
   Compress to: WhisperRuntime-v1.0.zip
   ```

## Advanced: Optimizing Build Time

### Pre-compiled Header (PCH) Strategy

The plugin uses `UseExplicitOrSharedPCHs` for best compatibility:

```csharp
PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
```

For faster builds in large projects, consider:
```csharp
PCHUsage = ModuleRules.PCHUsageMode.UseSharedPCHs;
```

### Unity Build Configuration

For very large projects:
```csharp
// Faster compilation but larger binaries
bUseUnityBuild = true;
MinSourceFilesForUnityBuildOverride = 10;
```

## CI/CD Integration

### GitHub Actions Example

```yaml
name: Build WhisperRuntime Plugin

on: [push, pull_request]

jobs:
  build:
    runs-on: windows-latest
    
    steps:
    - uses: actions/checkout@v2
    
    - name: Setup UE
      uses: game-ci/unity-builder@v2
      
    - name: Build Plugin
      run: |
        RunUAT.bat BuildPlugin -Plugin="${{ github.workspace }}/WhisperRuntime.uplugin"
        
    - name: Upload Artifact
      uses: actions/upload-artifact@v2
      with:
        name: WhisperRuntime-Binaries
        path: Binaries/
```

## Getting Help

If you encounter build issues:

1. **Check the logs:**
   - Look in `Saved/Logs/` for detailed error messages
   - Search for "WhisperRuntime" or "whisper.cpp" in logs

2. **Clean rebuild:**
   ```
   Delete: Binaries/, Intermediate/, Saved/
   Regenerate project files
   Full rebuild
   ```

3. **Verify whisper.cpp integrity:**
   - Ensure all files copied correctly
   - Check file sizes match original whisper.cpp repo

4. **Update your IDE:**
   - Visual Studio 2022 (latest update)
   - Xcode 14+ (macOS)
   - Rider 2023.2+ (if using Rider)

---

**Build successful?** Head over to [QUICKSTART.md](QUICKSTART.md) to start using the plugin!

