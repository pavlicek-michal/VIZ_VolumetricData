# Illustrative Visualization of Volumetric Data

A real-time GPU volume ray-marching visualizer for anisotropic CT head scans (`256×256×113`, 1:1:2 spacing) built in **C++**, **OpenGL**, **GLSL**, and **Dear ImGui** for the VIZ course at CTU FEL, Prague.

**Authors:** Vojtěch Rumlar (Bruckner, Importance-Aware), Michal Pavlíček (DVR, ClearView)

**Technical Report:** [Illustrative Visualization of Volumetric Data (PDF)](https://michal-pavlicek.cz/reports/volumetric-ct.pdf)

| ClearView G-Buffer (Normals) | ClearView (Curvature) | ClearView Result |
| :---: | :---: | :---: |
| ![ClearView Normals](/report/report_images/clearview_normal.png) | ![ClearView Curvature](/report/report_images/clearview_curvature.png) | ![ClearView Result](/report/report_images/clearview_result.png) |

---

## Rendering Pipelines

All modes run on the GPU using front-to-back ray marching with slab-method AABB intersection using OpenGL.

- **Direct Volume Rendering (DVR):** Baseline front-to-back alpha compositing with interactive transfer function editing.
- **Context-Preserving Volume Rendering (Bruckner et al., 2005):** Single-pass opacity modulation preserving silhouettes.
- **Importance-Aware Composition (de Moura Pinto & Freitas, 2010):** Single-pass gradient-driven importance.
- **ClearView Focus+Context (Krüger et al., 2006):** Two-pass pipeline. Pass 1 ray-marches user-defined iso-surface layers and writes hit positions and normals to 2D textures. Pass 2 computes screen space curvature from neighboring normals and a user defined spherical hotspot.

---

## Performance

Benchmarked on an Apple MacBook Pro (M1 Pro, 32 GB RAM) at **`1200×800`** (ClearView tested with 3 active layers):

| Visualization Mode | 256 Steps | 1024 Steps | 2048 Steps |
| :--- | :---: | :---: | :---: |
| **DVR** | 112.3 FPS | 53.9 FPS | 26.7 FPS |
| **Context-Preserving (Bruckner)** | 119.9 FPS | 46.0 FPS | 24.6 FPS |
| **ClearView (3 layers)** | 66.7 FPS | 35.5 FPS | 34.2 FPS |

---

## Key Files

- `shaders/shader.frag` — Single-pass ray marching (DVR, Context-Preserving, Importance-Aware)
- `shaders/clearview.frag` — ClearView Pass 1 (per-layer iso-surface hit & normal extraction)
- `shaders/composite.frag` — ClearView Pass 2 (screen-space curvature, NPR shading, hotspot compositing)
- `src/main.cpp` & `src/graphics.cpp` — OpenGL setup, 3D volume texture upload, and render passes
- `src/gui.cpp` — ImGui controls for transfer functions, layers, and lighting

---

## Build & Run

Cross-platform (macOS & Windows) via CMake:

```bash
mkdir build && cd build
cmake ..
cmake --build .