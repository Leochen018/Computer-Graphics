# DirectX 12 Graphics Coursework

A real-time 3D renderer written from scratch in C++ on top of **DirectX 12**, built for the Computer Graphics module WM9M2 of the MSc Games Engineering at the University of Warwick.

The project currently loads an animated, skinned **T-Rex** model, drives it through an AI-style animation state machine (idle → walk → roar → run → attack → death) based on its distance to a target, and renders it with GPU skinning.

---

## Features

**Core DirectX 12 layer (`Core.h`)**
- Device, swap chain, command queue/allocators and command list setup
- GPU fences for CPU/GPU synchronisation and frame flushing
- Resource barriers, descriptor heaps (RTV / DSV / SRV) and a depth buffer
- Upload-heap helper for copying vertex, index and texture data to the GPU
- `PSOManager` that creates and caches pipeline state objects by name

**Shaders and constant buffers (`Reflection.h`)**
- HLSL shaders compiled at runtime with `D3DCompile` (`vs_5_0` / `ps_5_0`)
- Shader reflection that discovers constant buffers and their variables automatically, so values can be set by name (e.g. `update("VP", &vp)`)
- Ring-buffered constant buffers that support many draw calls per frame

**Geometry (`Mesh.h` / `Mesh.cpp`)**
- Generic vertex/index-buffer `Mesh`
- Static vertex format (position, normal, tangent, UV) and animated vertex format (adds 4 bone IDs + 4 bone weights)
- Built-in primitives: `Plane`, `Cube`, `Sphere` (configurable rings/segments/radius) and a screen-space triangle
- `StaticMesh` for loading non-animated `.gem` models

**Skeletal animation (`Animation.h`, `AnimationController.h`)**
- Bones, skeleton hierarchy and global inverse transform
- Keyframe animation with interpolation of position, rotation (quaternion) and scale
- Final bone matrices calculated on the CPU and applied in the vertex shader (up to 256 bones, 4 influences per vertex)
- `AnimationController` state machine that picks animations from the distance to a target and the model's health, with looping vs. play-once clips

**Textures (`Texture.h` / `Texture.cpp`)** *(work in progress)*
- Image loading with `stb_image`, RGB → RGBA conversion, upload to a GPU texture and creation of a shader resource view

**Model loading (`GEMLoader.h`)**
- Loads `.gem` model files: meshes (static or animated), bones and animation clips

**Utilities**
- `Math.h`: `Vec3`, `Vec4`, `Matrix`, `Quaternion`, `Color`, look-at and perspective projection
- `Window`: Win32 window with keyboard and mouse input
- `Timer`: high-resolution delta time

---

## Project structure

```
Directx12Graphics/
├── ComputerGraphicsCourseWork.slnx       Visual Studio solution
├── ComputerGraphicsCourseWork/
│   ├── WinMain.cpp                       Entry point, AnimatedModel class and main loop
│   ├── Core.h                            DirectX 12 device, command lists, heaps, PSOs
│   ├── Reflection.h                      Shader reflection + constant buffers
│   ├── Mesh.h / Mesh.cpp                 Meshes, vertex layouts, primitives, StaticMesh
│   ├── Animation.h                       Skeleton, animation sequences, instances
│   ├── AnimationController.h             Animation state machine
│   ├── Texture.h / Texture.cpp           Texture loading and upload
│   ├── GEMLoader.h                       .gem model loader
│   ├── Math.h                            Vector / matrix / quaternion maths
│   ├── Window.h / Window.cpp             Win32 window and input
│   ├── Timer.h                           Frame timer
│   ├── stb_image.h                       Third-party image loader
│   └── *.txt                             HLSL shader source files
└── Models/                               .gem models and their textures
    ├── TRex/
    ├── Animated Low Poly Farm Animals/
    ├── Dodgy Soldiers Animated/
    ├── Models/                           Static props (barrels, boxes, barriers, vehicles…)
    ├── Trees/, acacia_003/
    └── Carbine/, Uzi/, Containers/
```

### Shaders

| File | Stage | Used for |
|---|---|---|
| `vertex_shader.txt` | Vertex | Static meshes (world + view-projection transform) |
| `animated_vertex_shader.txt` | Vertex | Skinned meshes (blends 4 bone matrices per vertex) |
| `pixel_shader.txt` | Pixel | Normal-based colouring for debugging |
| `triangle_vertex_shader.txt` / `triangle_pixel_shader.txt` | Vertex / Pixel | Screen-space triangle with animated point lights |

---

## Requirements

- Windows 10 or 11
- A GPU that supports DirectX 12
- Visual Studio 2026 (platform toolset **v145**) with the **Desktop development with C++** workload
- Windows 10/11 SDK (provides `d3d12`, `dxgi` and `d3dcompiler`, which are linked automatically through `#pragma comment`)

The project is compiled as **C++20** for the **x64** platform.

---

## Building and running

1. Open `ComputerGraphicsCourseWork.slnx` in Visual Studio.
2. Choose the **x64** platform and a **Debug** or **Release** configuration.
3. Build and run (**F5**).

Shader files and models are loaded with **relative paths** (for example `../Models/TRex/TRex.gem`), so the working directory must be the `ComputerGraphicsCourseWork/` project folder. This is Visual Studio's default when you run from the IDE. If you launch the `.exe` directly, run it from that folder or the shaders and models will not be found.

### Controls

| Key | Action |
|---|---|
| `Esc` | Quit |

---

## Animation state machine

The T-Rex's behaviour is controlled by `AnimationController::update(dt, distanceToTarget, health)`:

```
            dist < 30                finished              dist < 5
 Idle ─┬──────────────► Roar ─────────────► Run ─────────────► Attack
  ▲    │ 5 s                                  │ dist > 40          │ finished & dist ≥ 5
  │    ▼                                      ▼                    ▼
  │  Idle2 ── 5 s ──► Walk ◄──────────────────┘◄───────────────────┘
  └──────── 8 s ──────┘

 health ≤ 0 (any state) ──► Death
```

Roar, Attack and Death play once; the other clips loop. Animation names are mapped per model through `AnimationNames`, so other animated models can reuse the same controller.

---

## Roadmap

- [ ] Texture manager and textured pixel shader
- [ ] Shader manager (shared, cached shaders)
- [ ] Free-moving camera with keyboard/mouse
- [ ] Lighting (diffuse/specular) and normal mapping
- [ ] Scene with static props, trees and multiple animated models
- [ ] Gameplay hooks for the animation controller (player distance, damage)

---

## Credits

- Framework and lecture material: University of Warwick, MSc Games Engineering – Computer Graphics module
- [stb_image](https://github.com/nothings/stb) by Sean Barrett (public domain / MIT)
- 3D models and animations supplied with the coursework in `.gem` format

## Author

Leo Chen, MSc Games Engineering, University of Warwick
