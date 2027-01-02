<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
-->

<picture>
 <source srcset="images/logo-reversed.svg" media="(prefers-color-scheme: dark)" alt="Flint Engine"  media="" style="width: 100%; max-width: 800px;" />
 <source srcset="images/logo.svg" media="(prefers-color-scheme: light)" alt="Flint Engine" style="width: 100%; max-width: 800px;" />
 <img src="images/logo.svg" alt="Flint Engine" style="width: 100%; max-width: 800px;" />
</picture>

# Flint

[![Tests](https://github.com/FlintEngine/flint/actions/workflows/tests.yml/badge.svg)](https://github.com/FlintEngine/flint/actions/workflows/tests.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)

Flint is an open-source **2D game engine built in C++20 on SDL3's GPU API**.

[Documentation](https://flintengine.dev) ·
[UI Language Tools](https://github.com/FlintEngine/ui-language-tools)

> **Alpha:** Flint is under active development. The public API and ABI may
> change before 1.0. Pin a specific commit or release tag when integrating Flint
> into a project.

## What is Flint?

Flint began as the rendering layer of a single-player dungeon crawler when I
migrated the game from SFML to SDL3. Over time, the rendering layer and other
reusable systems grew into a standalone engine.

Flint is deliberately focused on 2D games. It handles rendering, input, audio,
assets, and application lifecycle management while leaving gameplay architecture
and game-specific systems to the developer. Game logic is written directly in
C++, without a separate scripting layer or integrated game editor.

The engine continues to evolve alongside the game that started it.

## Features

- **GPU rendering** — batched sprites and geometry, draw layers, cameras, and
  embedded shaders using SDL3 GPU.
- **Game-module hot reload** — rebuild and reload compatible C++ state behavior
  without recreating existing state instances. Available in Debug builds when
  explicitly enabled.
- **Asset hot reload** — automatically reload cached textures and monitor other
  assets through revision-based watches.
- **Retained-mode UI** — layouts, labels, buttons, sliders, sprites, and
  keyboard and gamepad navigation.
- **FLML** — XML-based UI markup with a dedicated language server and editor
  integrations.
- **Core systems** — stack-based game states, windowing, keyboard, mouse and
  gamepad input, audio, asset loading, and logging.
- **CMake SDK** — install Flint as a CMake package or build it alongside a game.

| Platform | Default graphics backend |
| -------- | ------------------------ |
| Windows  | Vulkan                   |
| Linux    | Vulkan                   |
| macOS    | Metal                    |

Engine builds and SDK consumption are validated in CI on all three platforms.
See the [hot-reload guide](documentation/guides/game-module-reload.md) for the
current platform-specific runtime verification status.

## FLML

Flint Markup Language (`.flml`) lets you describe UI layouts separately from your
C++ application logic.

```xml
<context name="main-menu">
  <panel layout="vertical" gap="12">
    <label font-size="32">Main Menu</label>
    <button id="play">Play</button>
    <button id="quit">Quit</button>
  </panel>
</context>
```

<img src="images/readme-ui-example.png" style="max-width: 800px" alt="Rendered Example for FLML">

The [Flint UI Language Tools](https://github.com/FlintEngine/ui-language-tools)
provide syntax highlighting, completion, diagnostics, and other editing features
for compatible editors, including Visual Studio Code and JetBrains IDEs.

See [UI and FLML](documentation/guides/ui-and-flml.md) for the supported widgets,
layout properties, and C++ callback integration.

## Getting Started

To build Flint from source, you will need a C++20-compatible compiler,
CMake 3.25 or newer, Git, Ninja (for the provided presets), and compatible GPU
hardware and drivers. Source builds also require `glslc`, `xxd`, and, on macOS,
`spirv-cross`.

Follow the [Getting Started guide](documentation/guides/getting-started.md) for
platform-specific development packages and installation instructions.

### Build and run the minimal example

```sh
git clone --recursive https://github.com/FlintEngine/flint.git
cd flint
cmake --preset debug -DFLINT_BUILD_EXAMPLES=ON
cmake --build --preset debug --target MinimalExample
```

CMake acquires the engine dependencies during configuration. An internet
connection is required for initial dependency acquisition.

Run the example from `build/debug/examples/minimal/` using
`MinimalExample.exe` on Windows or `./MinimalExample` on Linux and macOS.

Flint also supports independent SDK installation using CMake. See the
[SDK installation and integration instructions](documentation/guides/getting-started.md#install-the-flint-sdk)
for details.

## Requirements

### General

- A C++20-compatible compiler and standard library.
- CMake 3.25 or newer.
- Git.
- Ninja when using the provided CMake presets.
- A GPU compatible with the selected SDL3 GPU backend.

Clang is the primary development toolchain. Flint has also been successfully
built and consumed using MSVC.

### Platform Support

| Platform | Graphics backend | Architecture   |
| -------- | ---------------- | -------------- |
| Windows  | Vulkan           | x86-64         |
| Linux    | Vulkan           | x86-64         |
| macOS    | Metal            | ARM64 / x86-64 |

These are the platforms, architectures, and default graphics backends currently
validated through engine and game development.

### Building Flint from Source

Building Flint from source additionally requires:

- `glslc` — GLSL to SPIR-V shader compiler.
- `xxd` — shader binary embedding.
- `spirv-cross` — required on macOS for Metal shader generation.
- Platform-specific development libraries.

Applications consuming an installed Flint SDK do not need to regenerate Flint's
built-in shaders.

## Getting Started

### Clone the Repository

```bash
git clone --recursive https://github.com/FlintEngine/flint.git
cd flint
```

Flint uses CMake's `FetchContent` to download and build its third-party
dependencies.

An internet connection is required during initial source-based dependency
acquisition.

### Windows

Install the following:

- Visual Studio with Desktop Development with C++.
- CMake.
- Git.
- Vulkan SDK.
- Ninja, if using the provided CMake presets.

Ensure `glslc` and `xxd` are available on PATH.

Git for Windows includes `xxd`, typically located in:

```text
C:\Program Files\Git\usr\bin
```

### Linux

The following dependencies are used by the Ubuntu 24.04 build environment:

```bash
sudo apt-get update

sudo apt-get install -y \
    build-essential clang cmake git ninja-build \
    glslc xxd \
    libx11-dev libxext-dev libxrandr-dev \
    libxcursor-dev libxfixes-dev libxi-dev \
    libxinerama-dev libxrender-dev libxss-dev \
    libxkbcommon-dev libwayland-dev \
    libegl1-mesa-dev libgl1-mesa-dev libudev-dev \
    libasound2-dev libpulse-dev libdbus-1-dev \
    libfreetype-dev libharfbuzz-dev
```

Equivalent packages may be available through other Linux distributions.

### macOS

Install Xcode Command Line Tools:

```bash
xcode-select --install
```

Install the required build tools using Homebrew:

```bash
brew install cmake git ninja shaderc spirv-cross
```

Ensure `xxd` is also available on PATH.

macOS 14.6 is the deployment target currently used by the validated game
integration.

## Building from Source

Flint provides CMake presets for Debug and Release builds.

### Debug

```bash
cmake --preset debug
cmake --build --preset debug
```

### Release

```bash
cmake --preset release
cmake --build --preset release
```

### Using Other CMake Generators

Flint also supports CMake's default platform generator, including Visual Studio.

```bash
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug

cmake --build build/debug --config Debug
```

For Release:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release

cmake --build build/release --config Release
```

Flint currently uses one build configuration per build directory, including when
using multi-configuration generators.

Use separate build directories for Debug and Release.

### Build Configurations

| Feature                | Debug              | Release                 |
| ---------------------- | ------------------ | ----------------------- |
| Flint library          | Shared             | Static                  |
| Game-module hot reload | Available          | Disabled                |
| Asset hot reload       | Enabled by default | Disabled by default     |
| GPU resource tracking  | Enabled            | Disabled                |
| Debug symbols          | Enabled            | Configuration dependent |
| Compiler optimization  | Debug              | Release                 |
| Default use case       | Development        | Distribution            |

### CMake Options

| Option                     | Description                                      |
| -------------------------- | ------------------------------------------------ |
| `CMAKE_BUILD_TYPE`         | Selects Debug or Release                         |
| `FLINT_BUILD_TESTS`        | Builds the Flint test suite                      |
| `FLINT_BUILD_EXAMPLES`     | Builds Flint example applications (default: OFF) |
| `FLINT_WARNINGS_AS_ERRORS` | Treats compiler warnings as errors               |
| `CMAKE_INSTALL_PREFIX`     | Specifies the SDK installation directory         |

When building Flint as a standalone project, tests are enabled by default.

To build only the engine and its dependencies:

```bash
cmake -S . -B build/release \
    -DCMAKE_BUILD_TYPE=Release \
    -DFLINT_BUILD_TESTS=OFF

cmake --build build/release --config Release
```

### Shader Compilation

Flint's built-in shaders are generated automatically as part of the CMake build.

The shader generation pipeline converts GLSL into SPIR-V bytecode and, on macOS,
Metal Shading Language. The resulting shader data is embedded into C++ headers
and compiled into the engine.

Unchanged shader files are skipped during subsequent builds.

To manually regenerate all built-in shaders:

**Linux / macOS**

```bash
bash scripts/generate-shaders.sh --force
```

**Windows**

```bat
scripts\generate-shaders.bat --force
```

## Installing the Flint SDK

Flint can be built and installed independently of the application consuming it.

After building the desired configuration, install the SDK using CMake:

```bash
cmake --install build/debug \
    --config Debug \
    --prefix install/debug

cmake --install build/release \
    --config Release \
    --prefix install/release
```

The installation includes:

- Flint public headers.
- Engine libraries.
- Third-party dependency libraries and headers.
- CMake package configuration and exported targets.
- Installed runtime dependencies.
- License materials and third-party notices.

A typical installation follows this structure:

```text
install/
├── debug/
│   ├── include/
│   ├── lib/
│   └── share/
└── release/
    ├── include/
    ├── lib/
    └── share/
```

On Windows, runtime DLLs are also installed into the SDK's `bin/` directory.

## Integration

Flint supports two primary CMake integration workflows.

### Option 1 — Installed SDK

The recommended approach for developing applications independently of the
engine.

```cmake
cmake_minimum_required(VERSION 3.25)

project(YourGame LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)

add_executable(YourGame main.cpp)

target_link_libraries(YourGame PRIVATE Flint::Flint)

flint_stage_runtime_dependencies(YourGame)
```

Configure your application against the installed Flint SDK:

## Minimal Example

A Flint application derives from `Flint::Application` and supplies an initial
state that handles input, updates the game, and submits rendering work.

```cpp
#include <flint/core/application.h>
#include <memory>

class GameState final : public Flint::State {
  public:
    void handleInput(Flint::IWindow &window) override {
      window.pollEvents([](const Flint::AppEvent &) {});
    }

    void update(float) override {}

    void render(Flint::GPURenderer &, Flint::IWindow &) override {}
};

class Game final : public Flint::Application {
  public:
    explicit Game(const Flint::FlintConfig &config)
      : Application(config) {}

  protected:
    void onInit() override {
      getRenderer().setClearColor({213, 81, 40});
    }

    std::unique_ptr<Flint::State> createInitialState() override {
      return std::make_unique<GameState>();
    }
};

int main() {
  Flint::FlintConfig config;
  config.app.appName = "HelloFlint";
  config.app.windowTitle = "Hello, Flint!";
  config.app.width = 1280;
  config.app.height = 720;

  Game game(config);
  game.run();
}
```

![A minimal Flint application running on Windows](documentation/images/guides/getting-started-minimal-example.png)

The complete, buildable example is available in [`examples/minimal`](examples/minimal).

### CMake integration

Once you have installed the SDK, link your application against `Flint::Flint`:

```cmake
cmake_minimum_required(VERSION 3.25)
project(HelloFlint LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)
add_executable(HelloFlint main.cpp)
target_link_libraries(HelloFlint PRIVATE Flint::Flint)
flint_stage_runtime_dependencies(HelloFlint)
```

Use `CMAKE_PREFIX_PATH` to locate the installed SDK. Make sure your application
and the SDK use compatible toolchains, architectures, and build configurations.
Create an `assets/` directory accessible from the application's working directory.

Alternatively, build Flint alongside your application using CMake's `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.25)
project(HelloFlint LANGUAGES C CXX)

include(FetchContent)
set(FLINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    Flint
    GIT_REPOSITORY https://github.com/FlintEngine/flint.git
    GIT_TAG        YOUR_FLINT_COMMIT
)
FetchContent_MakeAvailable(Flint)

add_executable(HelloFlint main.cpp)
target_link_libraries(HelloFlint PRIVATE Flint::Flint)
flint_stage_runtime_dependencies(HelloFlint)
```

Replace `YOUR_FLINT_COMMIT` with the exact commit you want to use (or a release
tag once one is available).

## Documentation

The [documentation website](https://flintengine.dev) includes the engine guides
and generated C++ API reference. The guide sources are also available here:

- [Getting Started](documentation/guides/getting-started.md)
- [Architecture and Lifecycle](documentation/guides/architecture.md)
- [Graphics and Rendering](documentation/guides/rendering.md)
- [Assets and Packaging](documentation/guides/assets.md)
- [Input and Windows](documentation/guides/input-and-window.md)
- [State Management](documentation/guides/state-management.md)
- [UI and FLML](documentation/guides/ui-and-flml.md)
- [Game-Module Hot Reload](documentation/guides/game-module-reload.md)
- [Legal & Licensing](documentation/legal/index.md)

## Roadmap

Planned development includes entity and scene management, AI and pathfinding,
world and level systems, spatial audio, precompiled SDK distribution, and more
examples. Establishing a stable API, reliable distribution, and verified
technical documentation are priorities on the path to 1.0.

## Contributing

Bug reports, reproducible issues, feedback, and contributions are welcome.
When reporting a problem, include the Flint commit, platform, compiler, build
configuration, relevant logs, and steps to reproduce it.

For major changes, open an issue for discussion first. See the
[documentation contribution guide](documentation/guides/contributing.md) for
writing and building the documentation.

## License

<!-- REUSE-IgnoreStart -->

Flint is released under the [MIT License](LICENSE).

Copyright © 2025-2026 Manuel Osorio.

<!-- REUSE-IgnoreEnd -->

Third-party components retain their own licenses. See
[Third-Party Notices](THIRD_PARTY_NOTICES.md) and the [license texts](LICENSES/).

## Credits

Created and maintained by [Manuel Osorio](https://manuelosorio.me).

Flint is built with [SDL3](https://github.com/libsdl-org/SDL),
[SDL_image](https://github.com/libsdl-org/SDL_image),
[SDL_ttf](https://github.com/libsdl-org/SDL_ttf),
[SDL_mixer](https://github.com/libsdl-org/SDL_mixer),
[spdlog](https://github.com/gabime/spdlog), and
[TinyXML2](https://github.com/leethomason/tinyxml2).
Tests use [Doctest](https://github.com/doctest/doctest), and the default UI font is
[Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans).
