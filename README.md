# Physarum Polycephalum Simulation (WebGPU & C++)

![License](https://img.shields.io/badge/License-MIT-blue.svg)
![C++](https://img.shields.io/badge/C++-20-purple.svg)
![WebGPU](https://img.shields.io/badge/API-WebGPU-green.svg)

High-performance, GPGPU-driven simulation of the *Physarum polycephalum* (slime mold) based on Jeff Jones' model. Written in modern C++ and powered by **WebGPU**, this project simulates over 100,000 independent agents acting and steering purely on the GPU using Compute Shaders.

*(`![Simulation Demo](demo.png)`)*

## Features

* **GPGPU Compute Pipeline:** The entire core logic (agent movement, steering, sensor logic) runs on the GPU via WGSL compute shaders
* **Ping-Pong Architecture:** Utilizes alternating texture binding (Ping-Pong textures) to smoothly blur and decay the trail map without race conditions.
* **Complex Emergent Behavior:** Agents leave a chemical trail, read the environment using three forward-facing sensors, and steer towards higher trail concentrations, naturally forming complex, fractal-like organic structures.

## Technologies Used

* **C++20**
* **WebGPU (Dawn / wgpu-native):** Next-generation graphics and compute API.
* **GLFW:** Window creation and input handling.
* **glfw3webgpu:** Bridge for creating WebGPU surfaces via GLFW.
* **WGSL:** WebGPU Shading Language for both compute and fullscreen render passes.
* **spdlog:** Fast C++ logging library

## Requirements

To build this project, you will need:
1. A C++20 compatible compiler (GCC, Clang, or MSVC).
2. CMake 3.15 or higher.
3. A GPU that supports WebGPU, Vulkan, DirectX 12, or Metal.

## Building the Project

1. Clone the repository:
   ```bash
   git clone https://github.com/groovyshark/physarum.git
   cd physarum
   ```
2. Generate build files and compile using CMake:
    ```bash
    mkdir build
    cd build
    cmake ..
    cmake --build .
    ```
3. Run the executable. The CMake script is configured to automatically copy the `shaders/` directory to the binary output folder.

## 🚀 Roadmap (Planned Features)

The simulation is actively evolving. Here is what is planned for the near future:

* [ ] **Real-time UI (Dear ImGui):** Integration for live parameter tweaking (sensor angle, decay rate, agent speed) to observe structural changes without recompiling.
* [ ] **Multispecies Ecosystem:** Introducing color-coded agents (e.g., Red, Green, Blue species) with complex inter-species attraction and repulsion matrices to form Voronoi-like cellular structures.
* [ ] **Interactive Environment:** Mouse inputs to dynamically place attractors (food sources) or repulsors (toxins) onto the simulation canvas in real-time.
* [ ] **Volumetric 3D (Raymarching):** Expanding the 2D texture into a 3D voxel grid and rendering the slime mold as a glowing, volumetric cloud.

---

## 👨‍💻 Author

**Viacheslav**  
*C++ Software Engineer & Game Developer*

Passionate about modern C++ standards, low-level graphics rendering pipelines, and building high-performance, data-oriented architectures. 

[![GitHub](https://img.shields.io/badge/GitHub-Profile-181717?logo=github)](https://github.com/groovyshark)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Connect-0A66C2?logo=linkedin)](https://linkedin.com/in/rzhevskiyva/)