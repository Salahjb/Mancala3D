#!/bin/bash
BUILD_DIR="build"
if [ "$1" == "--clean" ]; then
    echo "Cleaning build directory..."
    rm -rf "$BUILD_DIR"
fi
# 1. Configure project if needed
if [ ! -d "$BUILD_DIR" ] || [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    echo "Configuring Mancala3D..."
    cmake -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -S . -B "$BUILD_DIR"
fi

# 2. Build and ONLY run if build succeeds
echo "Building Mancala3D..."
if cmake --build "$BUILD_DIR" -j$(nproc); then
    EXEC="$BUILD_DIR/Mancala3D"
    if [ -f "$EXEC" ]; then
        echo "Running Mancala3D..."
        "$EXEC"
    else
        echo "Error: Executable not found after successful build!"
        exit 1
    fi
else
    echo "---------------------------------------"
    echo "BUILD FAILED! Fix errors to run the new version."
    exit 1
fi