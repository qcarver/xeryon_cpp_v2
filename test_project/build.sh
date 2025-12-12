#!/bin/bash

# Build script for xeryon test project

BUILD_DIR="build"

echo "Building xeryon test project..."

# Create build directory
mkdir -p ${BUILD_DIR}
cd ${BUILD_DIR}

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . -j$(nproc)

echo ""
echo "Build complete!"
echo "Run with: ./build/xeryon_test"
