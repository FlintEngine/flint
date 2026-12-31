# Getting Started {#getting-started}

This guide walks through building Flint from source, installing the engine as a
CMake SDK, and creating your first Flint-powered application.

Flint supports Windows, Linux, and macOS. Game logic is written directly in
C++20, while Flint provides the underlying application lifecycle, rendering,
windowing, input, audio, UI, and resource management systems.

> **Alpha notice:** Flint is currently in pre-1.0 development. Public APIs and
> ABI compatibility may change between releases. Pin an exact release tag or
> commit when integrating Flint into your project.

## Prerequisites

### General Requirements

- C++20-compatible compiler and standard library.
- CMake 3.25 or newer.
- Git.
- Ninja, when using the provided CMake presets.
- A GPU compatible with the selected graphics backend.
- Internet access for initial dependency acquisition.

When building Flint from source, the following shader tools are also required:

- `glslc` — compiles GLSL shaders into SPIR-V.
- `xxd` — embeds generated shader binaries into C++ headers.
- `spirv-cross` — converts SPIR-V into Metal Shading Language on macOS.

Flint acquires its third-party dependencies during CMake configuration. SDL3,
its extension libraries, and spdlog are obtained through CMake's `FetchContent`.
TinyXML2 and Doctest are downloaded directly into the build directory, with
Doctest required only when building tests.

SDL3 and its extension libraries do not need to be installed manually.

### Windows

Install:

- Visual Studio with the **Desktop development with C++** workload.
- CMake.
- Git for Windows.
- [Vulkan SDK](https://vulkan.lunarg.com/).
- Ninja, if using the provided CMake presets.

Ensure `cmake`, `git`, `glslc`, and `xxd` are available on PATH.

Git for Windows includes `xxd`, typically located in:

```text
C:\Program Files\Git\usr\bin
```

Verify the required tools:

```bat
cmake --version
git --version
glslc --version
xxd -v
```

When using Ninja with MSVC, run the build commands from a Visual Studio
Developer Command Prompt.

Alternatively, use CMake's default Visual Studio generator.

### Linux

The following packages are used by Flint's Ubuntu 24.04 build environment:

```sh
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

Other Linux distributions may provide equivalent packages under different names.

Ensure the installed compiler and standard library provide the C++20 features
required by Flint.

### macOS

Install Xcode Command Line Tools:

```sh
xcode-select --install
```

Install the required build tools using [Homebrew](https://brew.sh/):

```sh
brew install cmake git ninja shaderc spirv-cross
```

Ensure `xxd` is also available on PATH.

Flint uses Metal as its default graphics backend on macOS and supports Apple
Silicon and Intel builds.

The currently validated game integration uses macOS 14.6 as its deployment
target.

## Get the Source

Clone the Flint repository:

```sh
git clone --recurse-submodules https://github.com/FlintEngine/flint.git

cd flint
```

To use a specific Flint version:

```sh
git checkout <release-tag>

git submodule update --init --recursive
```

Replace `<release-tag>` with an available Flint release tag or an exact commit.

The initial CMake configuration downloads the required third-party dependencies
automatically.

## Build Configurations

Flint provides two primary build configurations.

| Feature                | Debug              | Release             |
| ---------------------- | ------------------ | ------------------- |
| Engine library         | Shared             | Static              |
| Game-module hot reload | Available          | Disabled            |
| Asset hot reload       | Enabled by default | Disabled by default |
| GPU resource tracking  | Enabled            | Disabled            |
| Compiler optimization  | Debug              | Release             |
| Intended use           | Development        | Distribution        |

Debug builds are intended for active game development and debugging.

Release builds prioritize optimized execution and static engine linkage.

Flint currently uses one configuration per CMake build directory, even when
using a multi-configuration generator such as Visual Studio.

Keep Debug and Release builds in separate directories.

## Build Flint

### Using CMake Presets

Flint includes CMake presets for Debug and Release builds using Ninja.

#### Debug

```sh
cmake --preset debug

cmake --build --preset debug
```

#### Release

```sh
cmake --preset release

cmake --build --preset release
```

The generated build directories are:

```text
build/
├── debug/
└── release/
```

### Using the Default CMake Generator

If you prefer to use your platform's default CMake generator, configure the
engine manually.

#### Debug

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug

cmake --build build/debug --config Debug
```

#### Release

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release

cmake --build build/release --config Release
```

On Windows, this allows CMake to generate Visual Studio projects when a
compatible Visual Studio installation is available.

Do not reuse an existing build directory with a different CMake generator or
compiler. Create a new build directory or remove the existing one before
changing toolchains.

### Building Without Tests

When Flint is built as a standalone project, its test suite is enabled by
default.

If you only need the engine and its dependencies, disable tests during
configuration:

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DFLINT_BUILD_TESTS=OFF

cmake --build build/release --config Release
```

### Universal macOS Builds

To build a universal SDK supporting both Apple Silicon and Intel architectures:

```sh
cmake -S . -B build/universal-release \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=14.6 \
    -DFLINT_BUILD_TESTS=OFF

cmake --build build/universal-release --config Release
```

Use a separate build directory for universal builds.

Applications consuming Flint must target an architecture supported by the
installed SDK.

## Run the Tests

Flint uses Doctest for unit testing and CTest for automated test execution and
application validation.

When using the provided CMake presets:

```sh
ctest --preset debug --no-tests=error
ctest --preset release --no-tests=error
```

For manually configured builds:

```sh
ctest --test-dir build/debug -C Debug --output-on-failure
ctest --test-dir build/release -C Release --output-on-failure
```

Engine tests require `FLINT_BUILD_TESTS=ON`. Graphical application validation
additionally requires `FLINT_BUILD_EXAMPLES=ON`.

Make sure the project has been built before running the tests.

### Test Filtering

To run only the engine unit tests:

```sh
ctest --preset debug -L unit
```

To run only graphical application validation:

```sh
ctest --preset debug -L graphics
```

To exclude graphical tests on systems without a compatible display or GPU
backend:

```sh
ctest --preset debug -LE graphics
```

### Continuous Integration

Continuous integration validates Debug and Release engine builds, unit tests,
and installed SDK consumption on Windows, Linux, and macOS.

Automated graphical application validation currently runs on Linux.

## Install the Flint SDK

Flint supports installation as a standalone CMake package.

After building the engine, install the desired configuration:

### Debug SDK

```sh
cmake --install build/debug --config Debug --prefix install/debug
```

### Release SDK

```sh
cmake --install build/release --config Release --prefix install/release
```

The resulting installation contains Flint's public headers, libraries, CMake
package configuration, third-party dependencies, and license materials.

A typical installation looks like this:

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

On Windows, runtime DLLs are also installed into the corresponding SDK's `bin/`
directory.

The `lib/` directory contains the libraries and exported CMake package
configuration used by consuming applications.

### SDK Compatibility

An installed Flint SDK must be compatible with the application consuming it.

Ensure the following match:

- Target operating system.
- CPU architecture.
- Build configuration.
- Compatible compiler and standard library.
- Compatible C++ runtime.

This is particularly important on Windows, where incompatible MSVC toolsets or
runtime libraries can produce linker errors or runtime failures.

Use the Debug SDK for Debug applications and the Release SDK for Release
applications.

## Run the Minimal Example

Flint includes a minimal application in `examples/minimal` that demonstrates the
application lifecycle, window creation, game states, and rendering
initialization.

### Building Alongside Flint

From the Flint repository root:

```sh
cmake --preset debug -DFLINT_BUILD_EXAMPLES=ON
cmake --build --preset debug --target MinimalExample
```

### Building Against an Installed SDK

After installing the Debug SDK:

```sh
cd examples/minimal

cmake --preset debug \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/debug

cmake --build --preset debug
```

Ensure the example uses a compiler and toolchain compatible with the installed
SDK.

### Running the Example

For builds alongside Flint, the executable is located in
`build/debug/examples/minimal/`.

For standalone builds, the executable is located in
`examples/minimal/build/debug/`.

Run `MinimalExample.exe` on Windows or `./MinimalExample` on Linux and macOS
from the corresponding directory.

![Minimal Flint application running on Windows](../images/guides/getting-started-minimal-example.png)

A successfully initialized Flint application running with a custom background
color.

### Automated Validation

The minimal example supports an automated validation mode that exercises
application initialization, the rendering loop, and shutdown without user
interaction.

```sh
ctest --preset debug -R MinimalExample.Validation --output-on-failure --no-tests=error
```

Testing must be enabled when configuring the project. Graphical validation
requires a compatible SDL3 GPU backend.

## Create Your First Application

Create a new project directory outside the Flint repository:

```text
hello-flint/
├── assets/
├── CMakeLists.txt
└── main.cpp
```

The `assets/` directory will serve as the application's default resource
directory.

### Configure the Application

Create a `CMakeLists.txt` file:

```cmake
cmake_minimum_required(VERSION 3.25)

project(HelloFlint LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)

add_executable(HelloFlint main.cpp)

target_link_libraries(HelloFlint PRIVATE Flint::Flint)

flint_stage_runtime_dependencies(HelloFlint)

add_custom_command(
    TARGET HelloFlint
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:HelloFlint>/assets"
    VERBATIM
)
```

The imported `Flint::Flint` target provides the engine's public include
directories, required compile definitions, and transitive library dependencies.

The `flint_stage_runtime_dependencies()` function copies runtime DLLs known to
CMake and supported MinGW compiler runtimes alongside the application executable
on Windows.

On Linux and macOS, the function performs no action.

The post-build command creates an empty asset directory alongside the
executable. Applications containing assets must also arrange for those assets to
be copied or packaged.

## Application Lifecycle

A Flint-powered application derives from `Flint::Application`.

The base application manages:

- SDL initialization.
- Window creation.
- GPU renderer initialization.
- Audio initialization.
- Asset loading and resource management.
- UI initialization.
- Game state management.
- The main application loop.
- Engine shutdown.

The application provides an initial game state through `createInitialState()`.

A game state derives from `Flint::State` and implements:

| Method          | Purpose                              |
| --------------- | ------------------------------------ |
| `handleInput()` | Process input and window events      |
| `update()`      | Advance game logic                   |
| `render()`      | Submit rendering work                |
| `onEnter()`     | Optional state activation callback   |
| `onExit()`      | Optional state deactivation callback |

## Implement the Application

Create `main.cpp`:

```cpp
#include <flint/core/application.h>

#include <memory>

class HelloState final : public Flint::State {
  public:
    void handleInput(Flint::IWindow &window) override {
      window.pollEvents([](const Flint::AppEvent &) {
        // Application-specific event handling.
      });
    }

    void update(float deltaTime) override {
      (void)deltaTime;
    }

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override {
      (void)renderer;
      (void)window;
    }
};

class HelloApplication final : public Flint::Application {
  public:
    explicit HelloApplication(const Flint::FlintConfig &config)
      : Application(config) {
    }

  protected:
    std::unique_ptr<Flint::State> createInitialState() override {
      return std::make_unique<HelloState>();
    }

    void onInit() override {
      getRenderer().setClearColor({213, 81, 40});

      FLINT_APP_INFO("Hello, Flint!");
    }
};

int main() {
  Flint::FlintConfig config;

  config.app.appName = "HelloFlint";
  config.app.appVersion = "0.1.0";
  config.app.appIdentifier = "com.example.hello-flint";

  config.app.windowTitle = "Hello, Flint!";
  config.app.width = 1280;
  config.app.height = 720;
  config.app.resizable = true;
  config.app.assetRoot = "assets";

  HelloApplication app(config);

  app.run();

  return 0;
}
```

This application creates a window, initializes Flint's runtime systems, and runs
a minimal game state with a custom background color.

Calling `pollEvents()` inside `handleInput()` allows Flint to process window
events, including its global quit and fullscreen handlers.

The application runs until the window is closed.

## Understanding FlintConfig

`Flint::FlintConfig` groups the configuration used to initialize a Flint
application.

```cpp
Flint::FlintConfig config;
```

The configuration contains four primary sections.

### Application Configuration

```cpp
config.app.appName = "HelloFlint";
config.app.appVersion = "0.1.0";
config.app.appIdentifier = "com.example.hello-flint";

config.app.windowTitle = "Hello, Flint!";
config.app.width = 1280;
config.app.height = 720;

config.app.resizable = true;
config.app.fullscreen = false;

config.app.assetRoot = "assets";
```

This section controls application metadata, window properties, and the default
asset root.

### Engine Configuration

```cpp
config.engine.backend = Flint::GRAPHICS_BACKEND::AUTO;
config.engine.presentMode = Flint::GRAPHICS_PRESENT_MODE::VSYNC;

config.engine.enableAudio = true;
config.engine.enableGamepads = true;
config.engine.enableHaptics = true;

config.engine.initTrueTypeFont = true;
config.engine.embedDefaultFont = true;
```

This section controls engine subsystems and GPU behavior.

When the graphics backend is set to `AUTO`, Flint selects:

- Vulkan on Windows and Linux.
- Metal on macOS.

Flint also exposes an explicit Direct3D 12 backend selection, although it is not
part of the default validated integration described in this guide.

### Logging Configuration

```cpp
config.logging.engineLevel = Flint::LOG_LEVEL::Info;
config.logging.applicationLevel = Flint::LOG_LEVEL::Debug;
```

Engine and application logging levels can be configured independently.

### Code Hot Reload Configuration

```cpp
config.codeHotReload.enabled = false;
```

Game-module hot reload requires a compatible Debug engine build and additional
game-module configuration.

It is disabled by default and is not required for the first application.

## Asset Loading

If no custom asset loader is provided, `Flint::Application` creates and owns a
disk-backed `Flint::FileSystem` asset loader using the configured asset root.

```cpp
config.app.assetRoot = "assets";
```

Asset paths are resolved relative to that directory.

For example:

```text
assets/
├── textures/
│   └── player.png
├── audio/
│   └── music.ogg
└── ui/
    └── main-menu.flml
```

The corresponding asset paths are:

```text
textures/player.png
audio/music.ogg
ui/main-menu.flml
```

Do not include the asset root itself when referencing individual assets.

### Providing a Custom Asset Loader

Applications can supply their own implementation of `Flint::IAssetLoader`.

Flint's disk-backed implementation can also be supplied explicitly:

```cpp
#include <flint/resource/filesystem.h>
```

An application constructor accepting an external asset loader might look like:

```cpp
HelloApplication(const Flint::FlintConfig &config,
                 Flint::IAssetLoader &assetLoader)
  : Application(config, assetLoader) {
}
```

The application can then be initialized with:

```cpp
Flint::FileSystem assets("assets");

HelloApplication app(config, assets);

app.run();
```

An externally provided asset loader must remain alive for the lifetime of the
application.

Custom asset loaders allow applications to provide alternative resource storage
and loading strategies without changing Flint's application or rendering
interfaces.

## Build Your Application

Configure the project using the installed Release SDK.

### Windows

From Command Prompt:

```bat
cmake -S . -B build ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_PREFIX_PATH=C:/path/to/flint/install/release

cmake --build build --config Release
```

Run the application from its executable directory.

For a Visual Studio-generated build, this will typically be:

```bat
cd build\Release

HelloFlint.exe
```

When using a single-configuration generator, the executable may instead be
located directly inside `build\`.

### Linux / macOS

```sh
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/release

cmake --build build --config Release
```

When using a single-configuration generator:

```sh
cd build

./HelloFlint
```

Multi-configuration generators may place the executable inside a
configuration-specific subdirectory.

If everything is configured correctly, a window titled **Hello, Flint!** should
appear with an orange background.

## Debug Development

To develop against the Debug SDK, configure your application in a separate build
directory.

```sh
cmake -S . -B build/debug \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/debug

cmake --build build/debug --config Debug
```

Debug builds use the shared Flint engine library.

The engine and its required shared libraries must be accessible to the operating
system's runtime loader.

On Windows, these libraries are typically staged next to the application
executable.

On Linux and macOS, development builds can use CMake-generated runtime search
paths. Redistributable applications require appropriate runtime library staging
and relocatable search paths.

## Rendering

Flint's renderer uses SDL3's GPU API.

The main application loop manages frame acquisition, UI rendering, batched draw
execution, and presentation.

Game states provide rendering work through their `render()` method.

The typical rendering lifecycle is:

1. Flint begins the frame.
2. The active game state's `render()` method is invoked.
3. Game drawables are submitted to the renderer.
4. Flint builds and executes the render queue.
5. The UI is emitted into the rendering pipeline.
6. Flint completes and presents the frame.

Applications using `Flint::Application` generally do not need to call
`beginFrame()`, `draw()`, or `endFrame()` manually inside a game state.

For more information, see [Rendering](rendering.md).

## Troubleshooting

### CMake Cannot Find Flint

Verify that the SDK has been installed:

```sh
cmake --install build/release --config Release --prefix install/release
```

Ensure `CMAKE_PREFIX_PATH` points to the SDK installation directory rather than
the engine source directory.

```sh
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/release
```

### Missing Shader Tools

When building Flint from source, ensure the required shader utilities are
available on PATH:

```sh
glslc --version

xxd -v
```

On macOS, also verify:

```sh
spirv-cross --version
```

Flint's shader generation scripts run automatically during engine builds.

### Missing DLLs on Windows

Ensure runtime dependency staging is configured for your application target:

```cmake
target_link_libraries(HelloFlint PRIVATE Flint::Flint)

flint_stage_runtime_dependencies(HelloFlint)
```

Rebuild the application to stage its runtime dependencies alongside the
executable.

Ensure the application and installed SDK use compatible compiler toolchains and
C++ runtimes.

### Unresolved External Symbols on Windows

Verify that the engine and application use compatible MSVC toolsets and C++
runtimes.

Building the SDK with a newer MSVC toolset and linking it using an older toolset
can cause unresolved standard library symbols.

Use compatible toolchains for both projects and rebuild the SDK if necessary.

### Window Does Not Respond or Close

Ensure the active game state polls window events:

```cpp
void handleInput(Flint::IWindow &window) override {
  window.pollEvents([](const Flint::AppEvent &) {
  });
}
```

Flint processes global window events during event polling.

### GPU Initialization Fails

Verify that your graphics drivers support the selected SDL3 GPU backend.

Using automatic backend selection is recommended:

```cpp
config.engine.backend = Flint::GRAPHICS_BACKEND::AUTO;
```

### Assets Cannot Be Found

The default asset root is relative to the application's process working
directory.

Ensure that the configured asset directory exists and that the application is
launched from the expected working directory.

### Engine Changes Are Not Reflected in the Application

When consuming an installed SDK, changes to the Flint source tree do not
automatically update the installed libraries.

Rebuild and reinstall the engine:

```sh
cmake --build build/debug --config Debug

cmake --install build/debug --config Debug --prefix install/debug
```

Then rebuild the consuming application.

## Next Steps

Once your first Flint application is running, explore the engine's individual
systems.

- [Architecture](architecture.md) — understand the engine's structure and system
  boundaries.
- [Rendering](rendering.md) — learn how to submit drawables and use the GPU
  rendering pipeline.
- [Examples](../examples/index.md) — explore practical engine usage examples.

From here, you can introduce additional game states, load assets, render sprites
and geometry, construct user interfaces with FLML, and eventually integrate
game-module hot reload into your development workflow.
