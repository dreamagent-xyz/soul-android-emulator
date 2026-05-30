#!/bin/bash
set -e

cd /home/ubuntu/own_android_exe_app
mkdir -p build/windows
cd build/windows

echo "=== Cross-compiling Soul Android for Windows ==="
cmake ../.. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres

make -j$(nproc)

echo "=== Build complete ==="
ls -la
file *.exe 2>/dev/null || true
