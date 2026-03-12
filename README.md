# GravitySim

A real-time N-body gravity simulation built with C++ and raylib.

![demo](assets/demo.gif)

## Features

- Newtonian gravity between all particles
- Momentum-conserving particle merging on collision
- Mouse drag to spawn particles with custom velocity
- Dual gravitational anchors (suns)

## Dependencies

- CMake 3.21+
- [vcpkg](https://github.com/microsoft/vcpkg)
- raylib (installed automatically via vcpkg)

## Build
```bash
cmake -B build -S . -GNinja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake --build build
./build/GravitySim
```

## Controls

- Click and drag to spawn a particle — drag distance controls launch velocity
