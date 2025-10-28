#!/bin/bash
# Build whisper.cpp as static libraries for macOS

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
# From Source/ThirdParty/whispercpp → up to plugin root and into the sibling whisper.cpp checkout
WHISPER_SRC="$SCRIPT_DIR/../../../whisper.cpp"
BUILD_DIR="$SCRIPT_DIR/build"
LIB_DIR="$SCRIPT_DIR/lib/Mac"

echo "Building whisper.cpp for macOS..."

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure CMake for static libraries (CPU-only)
cmake "$WHISPER_SRC" \
  -DCMAKE_BUILD_TYPE=Release \
  -DGGML_STATIC=ON \
  -DBUILD_SHARED_LIBS=OFF \
  -DWHISPER_BUILD_TESTS=OFF \
  -DWHISPER_BUILD_EXAMPLES=OFF \
  -DGGML_CUDA=OFF \
  -DGGML_METAL=OFF \
  -DGGML_OPENCL=OFF \
  -DGGML_VULKAN=OFF \
  -DGGML_SYCL=OFF \
  -DGGML_BLAS=OFF \
  -DWHISPER_COREML=OFF \
  -DWHISPER_OPENVINO=OFF \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="14.0"

# Build
make -j$(sysctl -n hw.ncpu)

# Create lib directory
mkdir -p "$LIB_DIR"

# Copy libraries
cp src/libwhisper.a "$LIB_DIR/"
cp ggml/src/libggml.a "$LIB_DIR/"
cp ggml/src/libggml-base.a "$LIB_DIR/"
cp ggml/src/libggml-cpu.a "$LIB_DIR/"

echo "✅ Build complete!"
echo "Libraries installed to: $LIB_DIR"
ls -lh "$LIB_DIR"

