# 3D First-Person Escape Room (C++ / OpenGL / GLSL)

Interactive 3D first-person puzzle game built from scratch in **C++** and **modern OpenGL** as the final free-topic project for Computer Graphics.

## Features
- **First-Person Camera & Movement:** Smooth FPS navigation (`WASD` / rotation) with room and hallway boundary collision checks.
- **Custom GLSL Shaders & Dynamic Lighting:** Custom vertex/fragment shaders (`shader.vert`, `shader.frag`) supporting a toggleable player flashlight and a flickering environmental shelf lamp.
- **Interactive Puzzle Loop:** Discoverable clue notes, proximity interaction sensors, 3-digit locked chest validation, key pickup, hallway switch, and animated exit door.
- **Textured 3D Environment:** Multi-object textured room and corridor rendered via VAO/VBO pipelines and `stb_image`.

## Tech Stack
- **Language:** C++
- **Graphics & Math:** OpenGL, GLAD, GLFW, GLM, GLSL, `stb_image`

## Project Structure
- `escapeRoom.cpp` — Main game loop, camera/input handling, lighting, and puzzle state machine
- `shader.vert`, `shader.frag`, `shader_num.vert`, `shader_num.frag` — Custom GLSL shaders
- `texturas/` — Surface and clue textures
- `memoria_ProyectoFinal.pdf` — Design & implementation report
