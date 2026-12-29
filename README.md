# Tracing the Unbounded World

Final project for CSU4405 Computer Graphics, Trinity College Dublin, 2026.

A walk at night through a snowy forest that never ends. A character with a hurricane lantern walks between trees, rocks and bushes, and over a frozen lake. OpenGL 3.3 draws the scene. A ray tracer on the CPU adds the reflections in the ice and the soft shadows of the lantern.

## Build and run

Open the folder in CLion and run the target `snowy_forest_gi`, or use CMake in a terminal:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cd build
./snowy_forest_gi
```

The program has to start in the build folder, because it loads `../assets` and `../src/shaders` from there. The frame rate is in the title of the window.

## Keys

| Key | What it does |
|---|---|
| W, S | Walk forwards and backwards |
| A, D | Turn left and right |
| Arrow keys | Move the camera |
| R | Reset the camera |
| T | Ray tracing on and off |
| B | Bloom on and off |
| O | Ambient occlusion: on, only the occlusion, off |
| F | Fog on and off |
| N | Snow on and off |
| E, Q | Walk faster and slower |
| Space | Pause and continue |
| Esc | Close the program |

## Folders

| Folder | What is in it |
|---|---|
| `src/main.cpp` | Window, keys, camera and the passes of one frame |
| `src/world` | Endless world, 3D models, snow |
| `src/animation` | Skinned character |
| `src/raytracing` | Ray tracer |
| `src/graphics` | G-buffer |
| `src/render` | Shader loader |
| `src/shaders` | All shaders |
| `assets` | Models and textures |
| `external` | Libraries |

## Sources

**Code base:** Labs 2, 3 and 4 of CSU4405.

**Libraries:** GLFW 3.1.2, GLM 0.9.7.1, glad, tinygltf 2.9.3 (with nlohmann/json), stb.

**Models**
- Character and jogging animation: Lab 4
- Lantern: [Kerosene Lamp by Bruno Oliveira](https://poly.pizza/m/3wJ6loGTYJj), [CC-BY 3.0](https://creativecommons.org/licenses/by/3.0/)
- Rock: [Rock Snow by Quaternius](https://poly.pizza/m/eZRzCg5BcR), public domain (CC0)
- Bush: [Bush Snow by Quaternius](https://poly.pizza/m/H4IEAwYl1z), public domain (CC0)

**Textures**
- Bark and stone: made with Bing Image Creator (AI-generated)
- Snow, ice, pine and sky: made with scripts by Claude Opus 5.6

**Methods** (no code is copied from them)
- Moon shadows: [Common techniques to improve shadow depth maps](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/common-techniques-to-improve-shadow-depth-maps) and [Cascaded shadow maps](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/cascaded-shadow-maps), Microsoft Learn
- Reflections: [Ray Tracing in One Weekend](https://raytracing.github.io/books/RayTracingInOneWeekend.html), P. Shirley, T. D. Black and S. Hollasch
- Soft shadows: [Ray traced shadows](https://boksajak.github.io/files/RTG1_RayTracedShadows.pdf), J. Boksansky, M. Wimmer and J. Bittner, Ray Tracing Gems, 2019
- Tree of boxes (BVH): [Physically Based Rendering](https://pbr-book.org/), M. Pharr, W. Jakob and G. Humphreys, 4th edition
- Bloom: [Bloom in Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/bloom-in-unreal-engine), Epic Games
- Ambient occlusion: [Scalable ambient obscurance](https://research.nvidia.com/publication/2012-06_scalable-ambient-obscurance), M. McGuire, M. Mara and D. Luebke, 2012
- Fog: [Fog formulas (Direct3D 9)](https://learn.microsoft.com/en-us/windows/win32/direct3d9/fog-formulas), Microsoft Learn

## Use of AI

Google Gemini helped with the viability of the idea, with the architecture and with the first version of the code. Claude Opus 5.6 from Anthropic wrote most of the code of the main program (based on the labs), the ray tracer and the other effects, the scripts for the textures and the two snowy models, and this README. It also helped with solving bugs.
