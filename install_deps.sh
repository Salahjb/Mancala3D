#!/bin/bash
# Install development dependencies for the 3D Mancala project
# Requires sudo privileges

echo "Checking for apt-get..."
if command -v apt-get >/dev/null; then
    echo "Installing dependencies using apt-get..."
    sudo apt-get update
    sudo apt-get install -y build-essential cmake libgl1-mesa-dev libglew-dev libglfw3-dev libglm-dev libassimp-dev xorg-dev
    echo "Installation complete."
else
    echo "Error: 'apt-get' not found. This script supports Debian/Ubuntu-based systems."
    echo "Please manually install: OpenGL, GLEW, GLFW3, GLM, Assimp"
    exit 1
fi
