<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
-->

<img src="images/logo.svg" alt="Flint Engine" style="width: 100%; max-width: 800px;" />

# Flint

[![Tests](https://github.com/FlintEngine/flint/actions/workflows/tests.yml/badge.svg)](https://github.com/FlintEngine/flint/actions/workflows/tests.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)

A modern, cross-platform 2D game engine built in **C++20** on **SDL3's GPU
API**, featuring GPU-accelerated rendering, game-module hot reload, declarative
UI, and native C++ game development.

[Website](https://flintengine.dev) · [Documentation](https://flintengine.dev) ·
[UI Language Tools](https://github.com/FlintEngine/ui-language-tools)

> ### ⚠️ Status: pre-1.0 / alpha
>
> Flint is developed alongside an actively developed game, with features driven
> by practical game development needs.
>
> The public API and ABI may change between `0.x` releases, and there are no
> stability guarantees yet. Flint is available for experimentation, learning,
> and game development, but projects integrating it should **pin an exact
> release tag or commit**.
>
> CMake SDK installation is supported today. A stable public API is a goal for
> the `1.0` release.

<!--
Add a screenshot or GIF demonstrating Flint in action.

<img src="documentation/images/flint.png" alt="A game powered by Flint Engine" />
-->

## What is Flint?

Flint began as the SDL3 rendering layer of a single-player dungeon crawler
during its migration from SFML. As the project evolved, that rendering layer
grew into a standalone game engine with a deliberate boundary between engine
systems and game-specific logic.

Flint is intentionally a focused 2D engine rather than a general-purpose game
development platform. It provides the foundational systems needed to build games
while leaving game architecture and gameplay decisions in the hands of the
developer.

There is no scripting layer or proprietary game editor. Game logic is written
directly in C++.

### Design philosophy

- **Game-driven development** — engine features are informed by actual game
  development needs.
- **Native C++** — direct access to engine systems without an additional
  scripting abstraction.
- **Clear separation** — engine infrastructure and game-specific logic remain
  independent.
- **Cross-platform development** — consistent engine APIs across Windows, Linux,
  and macOS.
- **Fast iteration** — hot reload and reusable SDK installations reduce
  interruptions during development.
- **Focused scope** — prioritize practical 2D game development systems over
  unnecessary complexity.

## Features

### Rendering

- **Emission-based batched renderer** — drawables emit geometry into a
  `RenderQueue`, allowing compatible geometry to be combined into batched
  indexed draw calls.
- **Deterministic rendering** — predictable draw ordering with Background,
  Midground, Foreground, and UI layers.
- **GPU abstraction over SDL3** — GPU device, texture, buffer, pipeline, and
  rendering resource management.
- **Cross-platform graphics backends** — Vulkan on Windows and Linux, Metal on
  macOS.
- **Embedded shaders** — built-in GLSL shaders compiled to SPIR-V and
  cross-compiled to Metal Shading Language.
- **Text rendering** — SDL3_ttf integration, font and glyph caching, and an
  embedded default font.

### Development & Hot Reload

- **Game-module hot reload** — rebuild and reload game code during execution
  while preserving compatible live game state instances.
- **Automatic module rebuilds** — monitor source directories and invoke
  configurable build commands when files change.
- **Asset hot reload** — update supported assets during development without
  restarting the application.
- **GPU resource tracking** — development-time tracking of GPU resources.
- **CMake SDK installation** — build Flint independently and consume it through
  an installed CMake package.

### User Interface

- **Retained-mode UI system** — a measure/arrange layout engine with panels,
  labels, buttons, sprites, and sliders.
- **Declarative UI markup** — author interfaces using Flint's XML-based `.flml`
  language.
- **Flexible layouts** — horizontal and vertical arrangements, spacing,
  alignment, and layout-grow weighting.
- **Input navigation** — UI focus management and gamepad navigation.
- **Display scaling** — DPI and display-scale-aware UI rendering.
- **Language server** — context-aware completion, schema-aware diagnostics, and
  tag balancing.

### Core Systems

- Application lifecycle and configuration.
- Stack-based game state management.
- Deferred state transitions and lifecycle callbacks.
- Window and display management.
- Keyboard, mouse, and gamepad input.
- Event handling.
- Camera management.
- Audio playback through SDL3_mixer.
- Asset management and resource loading.
- PAK archive support.
- Application and engine logging.

## Status & Stability

| Area                                | Status         |
| ----------------------------------- | -------------- |
| GPU rendering and batching          | ✅ Implemented |
| Retained-mode UI                    | ✅ Implemented |
| FLML markup and language tooling    | ✅ Implemented |
| Windowing, input, audio, and camera | ✅ Implemented |
| Game state management               | ✅ Implemented |
| Game-module hot reload              | ✅ Implemented |
| Asset hot reload                    | ✅ Implemented |
| CMake SDK installation              | ✅ Implemented |
| Windows, Linux, and macOS builds    | ✅ Validated   |
| Independent SDK consumption         | ✅ Validated   |
| Public API and ABI stability        | ⚠️ Pre-1.0     |
| Precompiled SDK distribution        | 🗺️ Planned     |
| Precompiled dependency distribution | 🗺️ Planned     |
| Entity, AI, and world systems       | 🗺️ Planned     |
| Documentation and examples          | 🚧 In progress |

## Game-Module Hot Reload

Flint supports reloading native C++ game modules during execution.

In a development build, game-specific state implementations can be compiled into
a separate shared library. Flint can monitor source files, invoke the configured
build command, and load updated state operations into the running application.

Compatible state instances can remain alive across module reloads, allowing
developers to iterate on gameplay behavior without restarting the entire game.

The hot reload system includes:

- Configurable source watch directories.
- Configurable rebuild commands.
- Automatic and externally triggered module reloads.
- Game-module ABI version validation.
- State type, size, and alignment compatibility checks.
- Preservation of compatible existing game states.

Changes to state memory layouts, public interfaces, or other ABI-sensitive
structures may still require restarting the application.

Game-module hot reload is available in Debug builds and must be enabled through
the application's configuration.

<!--
Add a GIF demonstrating a gameplay change being applied through hot reload.
-->

## FLML — Declarative UI Markup

Flint's retained-mode UI system supports an XML-based markup language called
**Flint Markup Language (`.flml`)**.

Instead of constructing every UI element manually in C++, developers can
describe interface structures declaratively and load them into the application
at runtime.

```xml
<context name="example">
  <button id="close-button">
    <sprite id="close-icon" src="icons/close.png"/>
    Close Menu
  </button>

  <panel id="settings" layout="vertical" gap="8">
    <label font-size="18" font-weight="600">Settings</label>

    <slider id="volume" value="50" min="0" max="100"/>

    <panel id="actions" layout="horizontal" gap="8">
      <button id="apply">Apply</button>
      <button id="cancel">Cancel</button>
    </panel>
  </panel>
</context>
```

### Language Tooling

Flint provides a standalone language server for FLML development, including:

- Context-aware element and attribute completion.
- Schema-aware diagnostics.
- Unknown element and attribute detection.
- Enum value validation.
- Color validation.
- Suggested corrections.
- Stack-based tag balancing.

The language server is maintained separately in the
[FlintEngine/ui-language-tools](https://github.com/FlintEngine/ui-language-tools)
repository.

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

```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/release

cmake --build build --config Release
```

For Debug development, use the corresponding Debug SDK installation.

Ensure your application's compiler, target architecture, build configuration,
and C++ runtime are compatible with those used to build Flint.

Shared libraries and other required runtime dependencies must be available when
running or distributing the application.

### Option 2 — FetchContent

Flint can also be built alongside your application using CMake's `FetchContent`.

```cmake
cmake_minimum_required(VERSION 3.25)

project(YourGame LANGUAGES C CXX)

include(FetchContent)

set(FLINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    Flint
    GIT_REPOSITORY https://github.com/FlintEngine/flint.git
    GIT_TAG        v0.1.0
)

FetchContent_MakeAvailable(Flint)

add_executable(YourGame main.cpp)

target_link_libraries(YourGame PRIVATE Flint::Flint)

flint_stage_runtime_dependencies(YourGame)
```

Select Debug or Release when configuring the application.

Replace the example tag with an available Flint release tag or an exact commit.

Flint exposes SDL3, SDL3_image, SDL3_ttf, SDL3_mixer, and spdlog as public
dependencies. Linking against `Flint::Flint` provides the corresponding
transitive dependencies.

## Minimal Example

The repository includes a working [minimal application](examples/minimal) that
can be built alongside Flint or independently using an installed SDK.

### Building alongside Flint

```bash
cmake --preset debug -DFLINT_BUILD_EXAMPLES=ON
cmake --build --preset debug --target MinimalExample
```

### Building against an installed SDK

After installing the Flint SDK, configure the example independently:

```bash
cd examples/minimal

cmake --preset debug \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/debug

cmake --build --preset debug
```

Use the corresponding Release preset and SDK installation for Release builds.
Ensure the example uses a compatible compiler and toolchain.

### Application Structure

A Flint application derives from `Flint::Application` and provides an initial
game state.

Game states define their own input handling, update logic, and rendering
behavior.

```cpp
#include <flint/core/application.h>

#include <memory>

class GameState final : public Flint::State {
  public:
    void handleInput(Flint::IWindow &window) override {
      // Handle input.
    }

    void update(float deltaTime) override {
      // Update game logic.
    }

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override {
      // Submit drawables for rendering.
    }
};

class Game final : public Flint::Application {
  public:
    explicit Game(const Flint::FlintConfig &config)
      : Application(config) {
    }

  protected:
    std::unique_ptr<Flint::State> createInitialState() override {
      return std::make_unique<GameState>();
    }
};

int main() {
  Flint::FlintConfig config;

  config.app.appName = "Hello Flint";
  config.app.windowTitle = "Hello, Flint!";
  config.app.width = 1280;
  config.app.height = 720;

  Game game(config);
  game.run();

  return 0;
}
```

Flint handles the application lifecycle, window creation, engine initialization,
frame processing, state transitions, and rendering pipeline.

The application supplies its own game states and gameplay behavior.

### Automated Validation

The minimal application supports an automated validation mode that exits after
three render callbacks without requiring user interaction.

```bash
ctest --preset debug -R MinimalExample.Validation --output-on-failure
```

Validation requires a compatible SDL3 GPU backend.

## Testing

Flint uses Doctest for automated engine testing.

Run the Debug test suite:

```bash
ctest --preset debug
```

Run the Release test suite:

```bash
ctest --preset release
```

Continuous integration validates:

- Debug and Release engine builds.
- Automated engine unit tests.
- Integrated example application builds.
- SDK installation and runtime dependency staging.
- Independent SDK consumer compilation and execution.
- Standalone example application builds.
- Graphical application lifecycle validation on Linux.

Engine builds and SDK consumption are validated across Windows, Linux, and
macOS. Graphical execution in CI currently uses a virtual display and software
Vulkan implementation on Linux.

## Architecture

Flint maintains a separation between engine infrastructure and
application-specific game logic.

```mermaid
flowchart TD
    Game["Game / Application"]
    State["Game States"]
    Module["Reloadable Game Module"]

    Game --> State
    Module -. Hot Reload .-> State

    State --> Flint["Flint Engine"]

    Flint --> Graphics["Graphics & Rendering"]
    Flint --> UI["UI & FLML"]
    Flint --> Assets["Asset Management"]
    Flint --> Systems["Window, Input & Audio"]

    Graphics --> SDL["SDL3 & SDL GPU"]
    UI --> SDL
    Systems --> SDL
    Assets --> SDL

    SDL --> Vulkan["Vulkan"]
    SDL --> Metal["Metal"]
```

The engine provides reusable infrastructure while the application remains
responsible for gameplay rules, entities, AI, world structure, and other
game-specific systems.

## Project Structure

```text
flint/
├── cmake/            # CMake configuration and SDK installation
├── documentation/    # Documentation, guides, and examples
├── examples/         # Standalone and integrated example applications
├── images/           # Branding assets
├── include/flint/    # Public engine headers
├── res/              # Engine resources and shader sources
├── scripts/          # Development and build utilities
├── src/              # Engine implementation
├── tests/            # Engine unit tests and SDK validation
├── LICENSES/         # License texts
├── CMakeLists.txt
├── CMakePresets.json
├── LICENSE
└── THIRD_PARTY_NOTICES.md
```

## Technology Stack

| Component            | Technology            |
| -------------------- | --------------------- |
| Language             | C++20                 |
| Platform abstraction | SDL3                  |
| GPU rendering        | SDL3 GPU API          |
| Graphics backends    | Vulkan / Metal        |
| Shader language      | GLSL                  |
| Shader compilation   | shaderc / SPIRV-Cross |
| Text rendering       | SDL3_ttf              |
| Image loading        | SDL3_image            |
| Audio                | SDL3_mixer            |
| Logging              | spdlog                |
| XML parsing          | TinyXML2              |
| Testing              | Doctest               |
| Build system         | CMake                 |
| UI markup            | FLML                  |

## Roadmap

Flint's roadmap is driven by practical game development requirements.

### Engine Systems

- Entity and scene management.
- State-machine AI framework.
- Tile-grid pathfinding.
- Level and world management.
- Room graphs and transitions.
- Screen transitions and fades.
- Spatial audio.

### Developer Experience

- Precompiled dependency packages.
- Versioned binary SDK distribution.
- Improved build performance.
- Additional examples and sample games.
- Expanded documentation and tutorials.
- Improved SDK compatibility and version metadata.
- Continued improvements to hot reload and language tooling.

### Towards 1.0

- Mature core engine systems.
- Stable public API.
- Documented compatibility guarantees.
- Reliable installation and distribution workflows.
- Comprehensive documentation.
- Expanded automated testing.

Roadmap items represent planned development directions and are not commitments
to specific release dates.

## Documentation

Documentation is available at [flintengine.dev](https://flintengine.dev).

The engine repository also contains documentation sources, guides, and examples
in the [`documentation/`](documentation/) directory.

Documentation is evolving alongside the engine. Some systems may be implemented
before their corresponding guides are complete.

## Contributing

Flint is currently in active alpha development.

Bug reports, reproducible issues, technical discussions, and feedback are
welcome.

When reporting an issue, please include:

- Flint version or commit.
- Operating system and architecture.
- Compiler and compiler version.
- Build configuration.
- Relevant logs.
- Steps to reproduce the issue.

For significant architectural changes or new systems, opening a discussion or
issue before submitting a pull request is encouraged.

## License

<!-- REUSE-IgnoreStart -->

Flint is released under the **MIT License**.

See [LICENSE](LICENSE) for details.

Copyright © 2025-2026 Manuel Osorio.

<!-- REUSE-IgnoreEnd -->

## Credits

### Development

Created and maintained by [Manuel Osorio](https://manuelosorio.me).

### Libraries

Flint is built using the following open-source libraries:

- [SDL3](https://github.com/libsdl-org/SDL) — platform abstraction, multimedia,
  input, and GPU rendering.
- [SDL3_image](https://github.com/libsdl-org/SDL_image) — image loading.
- [SDL3_ttf](https://github.com/libsdl-org/SDL_ttf) — font and text rendering.
- [SDL3_mixer](https://github.com/libsdl-org/SDL_mixer) — audio playback and
  mixing.
- [spdlog](https://github.com/gabime/spdlog) — logging.
- [TinyXML2](https://github.com/leethomason/tinyxml2) — XML parsing.
- [Doctest](https://github.com/doctest/doctest) — automated testing.

### Assets

- [Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans) — embedded
  default font, licensed under the SIL Open Font License 1.1.

### Build Tools

- [CMake](https://cmake.org/)
- [Ninja](https://ninja-build.org/)
- [shaderc](https://github.com/google/shaderc)
- [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross)

For additional licensing information, including build-dependent and transitive
dependencies, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the
[LICENSES/](LICENSES/) directory.

---

**Flint Engine** — Built for games, shaped by game development.

[flintengine.dev](https://flintengine.dev)
