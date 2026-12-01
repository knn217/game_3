# game_3
version 3

# Walkthough
## Packaging
- Support Linux (Ubuntu 24, 26) and Windows 11, only tested on x64
- The binary comes as a single executable (check file `package_structure.linux-gnu.Release.txt`)
- SDL need to load a Vulkan bin at runtime (vulkan-1.dll, libvulkan.so). This binary is default on Linux, but not Windows, so Windows need to install Vulkan to run

## Language
- Main language is C++20, use modules instead of includes
- There is also slang shader

## Package manager
- Use Vcpkg for stability, apply custom ports and patches for packages that has issues with C++20
- Tested Conan for prebuilt binaries, but this option is quite fragile

## Windowing
- Use custom SDL fork for multi-keyboard detection with Wayland seats

## Rendering
- Use Vulkan SDK's vk-raii to free resources automatically

## Networking
- Use GNS from steam SDK
- Create a simple chat room that can work between devices in the same network
- NAT punching is not tested, since this need an actual account

## Audio
- Use a custom port of Tonic, to support creating custom synths with simple operators

# Building
- Run this command in Linux terminal, or Windows Git bash:
```Bash
bash ./setup.sh --config=Release -b -r
# For more info, run `bash ./setup.sh -h`
```