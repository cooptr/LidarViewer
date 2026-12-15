# LidarViewer

A lightweight 3D point cloud viewer written in C++17 and OpenGL 3.3. It loads LiDAR scans (LAS) and PLY point clouds, uploads them to the GPU, and lets you orbit around them and recolor them live.



<img width="786" height="619" alt="image" src="https://github.com/user-attachments/assets/edb5f390-83a7-4b2d-99e7-cdc9a89ad785" />


<img width="783" height="630" alt="image" src="https://github.com/user-attachments/assets/ff6fe329-c80f-47a3-96fc-007c949700ff" />


## Features

- **LAS loader** (versions 1.2 to 1.4, uncompressed): reads the header at fixed byte offsets, applies the scale and offset to the integer coordinates in double precision, and recenters the cloud before converting to float, so large real-world coordinates (UTM, State Plane) don't jitter.
- **ASCII PLY loader**: parses the header to find the vertex count and property order by name, so files with different column orders work. Faces are ignored.
- **Orbit camera**: left-drag to orbit, scroll to zoom, perspective projection with the aspect ratio following the window.
- **Live coloring** (switchable from the UI): by height, confidence, intensity, LAS classification, or the file's own RGB colors.
- **Adjustable point size** and an on-screen point count and FPS readout.
- **In-app file browser** for loading a different file while the viewer is running.
- **LAS details handled**: Z-up to Y-up axis conversion (without mirroring the scene), withheld points skipped, classification flags masked off before the color lookup, extra per-point bytes skipped using the header's record length.

## Building

### Requirements

- A C++17 compiler (developed with GCC 15)
- CMake 3.20 or newer (developed with 4.x)
- Python 3, used by glad to generate the OpenGL loader at configure time
- An OpenGL 3.3 capable GPU and driver

All libraries are fetched automatically with CMake `FetchContent`:

| Library | Version | Purpose |
|---|---|---|
| GLFW | 3.4 | window, context, input |
| glad | 0.1.36 | OpenGL function loader (GL 3.3 core) |
| GLM | 1.0.1 | vectors and matrices |
| Dear ImGui | 1.91.9 | UI panels |

### Linux / WSL packages

```bash
sudo apt install pkg-config build-essential python3 \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libgl1-mesa-dev
```

GLFW 3.4 also tries to build Wayland support on Linux. Either install `wayland-protocols libwayland-dev libxkbcommon-dev libwayland-bin`, or turn it off by adding `set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)` next to the other GLFW options in `CMakeLists.txt`.

### Build and run

```bash
cmake -B build
cmake --build build -j
./build/pcviewer path/to/cloud.las
```

glad 0.1.36 declares a very old minimum CMake version, which CMake 4+ rejects. `CMakeLists.txt` works around this by setting `CMAKE_POLICY_VERSION_MINIMUM` for that one dependency only.

## Controls

| Input | Action |
|---|---|
| Left mouse drag | Orbit the camera |
| Scroll wheel | Zoom in and out |
| Point size slider | Change the size of each point |
| Color by dropdown | Height, Confidence, Intensity, Class, or RGB |
| File browser panel | Pick a `.las` or `.ply` file to load |
| Drag and drop | Drop a `.las` or `.ply` file on the window to load it |
| Esc | Quit |

## Supported formats

| Format | Status |
|---|---|
| LAS 1.2 to 1.4, uncompressed | Supported (positions, intensity, classification) |
| PLY, ASCII | Supported (x/y/z, plus intensity, confidence and red/green/blue when present) |
| PLY, binary | Not yet |
| LAZ (compressed LAS) | Not supported; detected and rejected with a message |
| LAS point formats 6 to 10 | Supported, including their separate classification byte and withheld flag |

## Project layout

```
CMakeLists.txt
src/
  main.cpp            entry point
  renderer.cpp        render loop, UI panels, callbacks wiring
  window.*            GLFW window, GL context, glad, input callbacks
  shader.*            shader compile/link and uniform setters
  shaders.hpp         GLSL sources as raw string literals
  point_cloud.*       VAO/VBO ownership and the draw call
  ply_loader.*        PLY parsing, Point struct, normalization
  las_loader.*        LAS parsing and coordinate conversion
  file_browser.*      ImGui file browser
  app_state.hpp       camera, input, and UI state shared with callbacks
```

The loaders know nothing about OpenGL. They only return a `std::vector<Point>`, and the renderer only ever sees that vector.

## Design notes

- **Precision.** LAS stores coordinates as 32-bit integers with a scale and offset. Real scans use coordinates in the hundreds of thousands, which a 32-bit float can't resolve finely. The loader does the conversion and the center subtraction in `double`, and only the small recentered values become `float`.
- **Axis handling.** LAS is Z-up and the camera is Y-up. Swapping two axes alone would mirror the scene, so the mapping is `(x, z, -y)`, which is a pure rotation.
- **Normalization.** After loading, the cloud is centered on the origin and scaled so its longest side spans -1 to 1. The camera uses fixed distances and clip planes that work for any file.
- **GPU data path.** One VBO holds interleaved per-point data, one VAO records the attribute layout, and a single `glDrawArrays(GL_POINTS, ...)` draws the cloud. Per-point values pass through the vertex shader to the fragment shader, where a uniform selects the color mode.

## Running on WSL

WSL2 can silently fall back to Mesa's CPU renderer (`llvmpipe`), which makes a multi-million point cloud crawl. Check which device is rendering:

```bash
glxinfo -B | grep -E "renderer|Accelerated"     # needs: sudo apt install mesa-utils
```

You want a `D3D12 (...)` renderer and `Accelerated: yes`. If it says `llvmpipe`, force the GPU driver:

```bash
export GALLIUM_DRIVER=d3d12                     # add to ~/.bashrc to make it permanent
```

Also, dragging files from Windows Explorer onto a WSLg window isn't supported, which is why the viewer has a built-in file browser. Windows drives are available under `/mnt/c/`.



## Test data

- [Stanford 3D Scanning Repository](https://graphics.stanford.edu/data/3Dscanrep/): the bunny, as ASCII PLY
- [OpenTopography](https://opentopography.org/) and [USGS 3DEP](https://www.usgs.gov/3d-elevation-program): airborne LiDAR in LAS/LAZ (convert LAZ to LAS first, for example with PDAL's `pdal translate` or `las2las`)

## License

MIT. See [LICENSE](LICENSE).
