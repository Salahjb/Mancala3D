#!/bin/bash
# Install development dependencies for the 3D Mancala project
# Requires sudo privileges
# Arch Linux / pacman version

echo "Checking for pacman..."

if command -v pacman >/dev/null; then
    echo "Installing dependencies using pacman..."
    sudo pacman -Syu --needed \
        base-devel \
        cmake \
        mesa \
        glew \
        glfw \
        glm \
        assimp \
        libx11 \
        libxrandr \
        libxinerama \
        libxcursor \
        libxi
    echo "Installation complete."
else
    echo "Error: 'pacman' not found. This script supports Arch Linux."
    echo "Please manually install: OpenGL (mesa), GLEW, GLFW, GLM, Assimp"
    exit 1
fi

