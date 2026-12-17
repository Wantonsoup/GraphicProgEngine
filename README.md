# RealTimeRenderEngine

A Windows C++ real-time rendering project built with Visual Studio and Direct3D 11. The current scene combines textured and physically based rendered models, an animated directional light, a shadow map, frustum culling, and instanced tree geometry.

## What the project contains

- A Direct3D 11 renderer with a two-pass frame: render the scene into a depth shadow map, then render the lit scene.
- A PBR shader with albedo, normal, metallic, roughness, and ambient occlusion texture inputs. Press `1` through `6` to inspect the full PBR result, albedo, normals, metallic, roughness, and AO respectively.
- A cabin, terrain, stones, trees, and other test models. Tree groups use GPU instancing; selected models use view-frustum culling and cast shadows.
- A light and visible sphere that orbit the scene. The renderer includes a 2048 × 2048 shadow map.
- A live window-title performance readout showing FPS, CPU frame time, GPU frame time, draw calls, and triangle count. GPU timing may show `n/a` until a timing query is available.
- Supporting rendering examples and components for textured, bump-mapped, skybox, and light shaders.

## Requirements

- Windows.
- Visual Studio with the **Desktop development with C++** workload.
- The Visual C++ toolset selected by the project (`v145`) and a Windows 10 SDK. If Visual Studio reports that the toolset is missing, install it from Visual Studio Installer or select an installed toolset in the project properties.
- A Direct3D 11 capable graphics adapter.

The project uses the Windows SDK's Direct3D 11, DXGI, and DirectInput headers/libraries. The OBJ loader and DDS textures are included in the repository.

## Build and run

1. Open [`Engine.sln`](Engine.sln) in Visual Studio.
2. Select the `Debug` or `Release` configuration and the `x64` platform.
3. Build the `Engine` project, then run it from Visual Studio.
4. Set the debugger's **Working Directory** to the `Engine` project directory (`$(ProjectDir)`) if assets fail to load. The scene currently uses relative paths such as `../Engine/data/...`, so launching with a different working directory can make models or textures appear missing.

The current windowed mode is 1920 × 1080 and VSync is enabled. These settings are defined by `FULL_SCREEN` and `VSYNC_ENABLED` in `Engine/graphicsclass.h`.

## Controls

| Input | Action |
| --- | --- |
| `W` / `S` | Move forward / backward |
| `A` / `D` | Move left / right |
| `Up Arrow` / `Down Arrow` | Move up / down |
| Mouse | Look around |
| `Page Up` / `Page Down` | Look up / down |
| `1` | Full PBR shading |
| `2` | Albedo view |
| `3` | Normal view |
| `4` | Metallic view |
| `5` | Roughness view |
| `6` | Ambient occlusion view |
| `Esc` | Exit |

## Project layout

- `Engine/` — application, Direct3D device and rendering classes, shaders, and project file.
- `Engine/data/` — model and texture assets used by the scene, including PBR texture maps.
- `Engine.sln` — Visual Studio solution.

The main scene setup and render passes are in `Engine/graphicsclass.cpp`. Window creation and the application loop are in `Engine/systemclass.cpp`. Shader source files use `.vs` for vertex shaders and `.ps` for pixel shaders.

## Work completed in this project

- Added runtime performance information to the window title: FPS, CPU and GPU frame time, draw calls, and triangles.
- Built out PBR material rendering and debug views for inspecting the material maps.
- Added shadow-map rendering for scene objects and the floor/terrain, with a moving light and shadow bias controls.
- Added frustum-culling options and instancing for repeated tree geometry.
- Fixed a pixel-shader `GetDimensions` signature mismatch by using the appropriate texture dimensions call.
- Removed temporary CRT heap-check checkpoints after the shutdown issue stopped reproducing.

## Troubleshooting

- **Models or textures fail to load:** run with `Engine` as the working directory, and check that the referenced files exist under `Engine/data/`.
- **The project cannot find `v145`:** install that C++ toolset in Visual Studio Installer or change the project toolset to one installed on the machine.
- **The performance title says `GPU: n/a`:** GPU timing is collected asynchronously; allow a few frames for the first timing result.

## Challenges, Solutions and Decisions
During development, I faced challenges with shadow quality, texture loading, model imports, frustum culling, and performance. Shadows could appear distorted, detached from objects, or jagged, so I adjusted the directional light’s orthographic projection, shadow-map coverage, resolution, and depth bias to balance scene coverage with shadow detail. When textures failed to display, I checked their file paths and shader resource bindings. Imported models varied in scale, orientation, and mesh data, so I chose manageable assets and adjusted their transforms; I also checked geometry and texture coordinates when preparing OBJ files. Frustum culling initially hid some terrain, so I added a per-model option to disable culling where needed. I chose PBR to make wood, stone, and ground respond more naturally to light, and GPU instancing and culling to reduce repeated rendering work for trees and other objects. Instanced objects rendered, but their placement still needed refinement, and further performance testing would help quantify the benefits.
[Read the full project report](docs/Real-time-graphics-report.pdf) 
