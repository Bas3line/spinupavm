#!/bin/bash

echo "Building SpinUp VM..."

if [ ! -d "build" ]; then
    mkdir build
fi

cd build

cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo "Executable: build/spinupavm"
else
    echo "Build failed!"
    exit 1
fi