<div style="text-align: center; margin-bottom: 15px;" align="center">
    <h3><b>Geometry Sandbox</b></h3>
    <i>A sandbox for geometric ideas, interactive demos, and quick animations</i><br />
    <a href="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/build.yml?query=branch%3Amaster"><img src="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/linter.yml?query=branch%3Amaster"><img src="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/linter.yml/badge.svg"></a>
    <a href="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/test.yml?query=branch%3Amaster"><img src="https://github.com/NovikovNick/geometry-sandbox/actions/workflows/test.yml/badge.svg"></a>
</div>

![Geometry Sandbox Demo](docs/images/closest_point_on_plane_screenshot.png)

## Features

#### ⚙️ Animation Core
- **Any-level Property Interpolators:** setup the interpolation logic for properties at *any* nesting level, not just top-level transforms.
- **Compile-Time DSL Checks:** the animation DSL is validated **at compile time** — syntax errors, invalid property paths, and type mismatches

#### ⚡ High-Performance Rendering
- **Massive Object Count:** visualize **10K+ entities** simultaneously.
- **Optimized Architecture:** combines **Data-Oriented Design** (cache-friendly memory layout) with **GPU Instancing** (minimal draw calls).

#### 🛠 Tech Stack
- **raylib** – a simple and easy-to-use library to enjoy videogames programming.
- **EnTT** – a fast and reliable entity component system (ECS).
- **Dear Imgui** – bloat-free Graphical User interface for C++ with minimal dependencies.
- **Eigen** – a C++ template library for linear algebra: matrices, vectors, numerical solvers, and related algorithms.

#### 🦴 Development & Build
- **Multi-Platform:** native **Windows** builds + **WebAssembly (WASM)** browser deployment.
- **Quality Assurance:** **Unit Tests**, **Linter / Static analyzer**, **Sanitizers**, **Doxygen** documentation, and **Performance Benchmarks**.

## Getting Started
- `uv run ./scripts/cli.py server` deploys on localhost:8000
- `uv run ./scripts/cli.py build --preset linux-debug` compiles with the default CMake generator
- `uv run ./scripts/cli.py build --preset linux-debug --brep` builds BRep samples and initializes the OCCT submodule
- `uv run ./scripts/cli.py codestyle --preset linux-debug` compiles with clang-tidy enabled
- `uv run ./scripts/cli.py concat . -o /tmp/geometry-sandbox.txt --include src samples/meshes` collects the project sources into one text file

Check preset in `CMakePresets.json`

## 📚 Documentation & Samples

Documentation is available at [novikovnick.github.io/geometry-sandbox](https://novikovnick.github.io/geometry-sandbox/)

Docs are generated via [Doxygen](https://www.doxygen.nl/) from source file comments and from markdown files in the `docs/pages` directory.

| | |
|---|---|
| [![Closest point on plane](docs/images/closest_point_on_plane_screenshot.png)](https://novikovnick.github.io/geometry-sandbox/demo/closest-point-on-plane/) | **Closest point on plane**<br><br> This is a simple example of an interactive visualization of a geometric formula. This format is perfect for personal notes or articles. |
| [![Handedness of coordinate systems](docs/images/coord_handedness.gif)](https://novikovnick.github.io/geometry-sandbox/demo/camera-handedness/) | **Handedness of coordinate systems**<br><br> For now, this is just a camera with a handedness switch. Perhaps I'll expand the example later to demonstrate how the handedness of coordinate systems is related to the rotation direction and vertex order. |
| [![DollyZoom](docs/images/dolly_zoom.gif)](https://novikovnick.github.io/geometry-sandbox/demo/camera-dolly-zoom/) | **DollyZoom**<br><br> Sample with math to perform smooth transition from perspective projection -> almost orthographic perspective -> orthographic projection. And in reverse order. |
| | **Trackball rotation**<br><br> Rotate the displayed coordinate axes by dragging inside a virtual trackball. |

## ⚖ License
 
Geometry Sandbox is licensed under the MIT license.


- Отображение Point3D.
- Отображение Curve3D.
- Отображение параметрических поверхностей.
- Отображение TriangleMesh.
- Отображение нормалей.
Этап 2. Топология B-Rep
- Vertex.
- Edge.
- Wire.
- Face.
- Shell.
- Solid.