# 3D Mancala Game (OpenGL & C++)

## Overview
An interactive 3D implementation of the Mancala board game using OpenGL and C++. The project features a customizable 3D environment, mouse-based gameplay, and real-time visual adjustment.

## Features
- **3D Gameplay:** Full 3D board with interactive pits.
- **Mouse Interaction:** Click on pits to move seeds (Ray-casting).
- **Camera System:** Fly camera (W/A/S/D) and mouse look.
- **Customization (ImGui):** 
    - Change Board and Seed colors.
    - Adjust Light position and intensity.
    - Reset game state.
- **Game Logic:** Implements full Mancala rules including extra turns and captures.
- **Graphics:** Phong lighting model, multiple light source support, and depth testing.

## Controls
- **W / A / S / D:** Move camera.
- **Mouse:** Look around.
- **Left Alt:** Toggle Mouse Cursor (to interact with UI or Pits).
- **Left Mouse Click:** Select a pit to make a move.
- **Escape:** Exit the application.

## Prerequisites
- **Linux** (Tested on Ubuntu/Debian)
- **CMake** (v3.14+)
- **OpenGL Development Libraries**
- **GLFW3, GLEW, GLM, Assimp**

## Installation & Build
1. Install dependencies:
   ```bash
   chmod +x install_deps.sh
   ./install_deps.sh
   ```
2. Build the project:
   ```bash
   mkdir build
   cd build
   cmake ..
   make
   ```
3. Run the application:
   ```bash
   ./Mancala3D
   ```

## Project Structure
- `src/`: Source code (`main.cpp`, `Shader.cpp`).
- `include/`: Header files (`Camera.h`, `MancalaBoard.h`, `Model.h`, `Mesh.h`).
- `assets/shaders/`: Vertex and Fragment shaders.
- `docs/`: Documentation and project report.
