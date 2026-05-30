#!/bin/bash
set -e

cd /home/ubuntu/own_android_exe_app
mkdir -p build/linux
cd build/linux

echo "=== Building Soul Android for Linux ==="
cmake ../.. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

echo "=== Build complete ==="
ls -la
