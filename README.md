# Eigen

A physically-based rendering engine built from scratch as part of the Computer Graphics course at Saarland University.

---

## Overview

Eigen is a custom rendering engine that implements physically-based rendering (PBR) techniques to generate photorealistic images. The project explores core computer graphics concepts including ray tracing, material models (BSDFs), lighting, sampling strategies, and post-processing effects.

**Key capabilities:**
- Path tracing with multiple integrators
- Support for various material models (diffuse, specular, dielectric, etc.)
- Area lights and environment map illumination
- Thin lens camera for depth of field effects
- Denoising and tone mapping post-processing
- Blender scene exporter for easy asset integration

---

## Features

- **Materials**: Diffuse, specular reflection, dielectric (glass), conductor, various BSDF models
- **Cameras**: Perspective and thin lens camera with depth of field
- **Lighting**: Point lights, area lights, environment maps with importance sampling
- **Integrators**: Direct lighting, path tracing, normal visualization
- **Sampling**: Stratified, independent, low-discrepancy sequences
- **Post-processing**: Denoising, tone mapping operators, bloom effect
- **Special effects**: Alpha masking, normal mapping, texture support

See the `features/` directory for detailed documentation on individual features.

---

## Getting Started

### Prerequisites

- **C++ Compiler**: C++17 compatible (GCC, Clang, MSVC)
- **CMake**: 3.10 or higher
- **Dependencies**: Handled automatically via submodules (STB, TinyEXR, miniz, etc.)

### Building

```bash
# Clone the repository
git clone https://github.com/AnchitGupta22/Eigen.git
cd Eigen

# Create build directory
mkdir build && cd build

# Configure and build
cmake ..
make -j$(nproc)
```

The compiled executable will be in the `build/` directory.

### Running

```bash
# Render a scene
./Eigen path/to/scene.xml

# Example scenes are located in blender_exporter_task/
./Eigen ../blender_exporter_task/test_scene_2.xml
```

---

## Blender Exporter

The project includes a Blender addon to export scenes directly to Eigen's XML format:

1. Build the exporter:
   ```bash
   cd blender_exporter
   ./build_plugin.sh  # or build_plugin.bat on Windows
   ```

2. Install the addon in Blender:
   - Open Blender → Edit → Preferences → Add-ons
   - Click "Install..." and select `blender_exporter/lightwave_blender.zip`
   - Enable "LightWave Exporter"

3. Export your scene:
   - File → Export → LightWave Scene (.xml)

See `blender_exporter/README.md` for detailed usage.

---

## Example Renders

The `final_scene_files/` directory contains our final rendered scene files. Check out the high-quality 4K renders demonstrating the engine's capabilities.

![Final Render](final_scene_files/final_render.jpeg)
*Final rendered scene with post-processing (denoising and tone mapping)*

For a detailed breakdown of implemented features, see the `features/` directory.

---

## License

This project is licensed under the MIT License - see the `LICENSE` file for details.

---

## Acknowledgments

- Course staff at Saarland University for guidance and framework
- [pbrt](https://www.pbr-book.org/) for theoretical foundations
- Third-party libraries: STB, TinyEXR, miniz, Intel OIDN

---

## Contact

For questions or collaboration, feel free to open an issue on GitHub or reach out via the repository.
