# Game Module Hot Reload {#game-module-hot-reload}

## Overview

Game Module Hot Reload brings code hot reloading to Flint-powered applications,
reducing the need to restart an application after modifying game state behavior.

Flint can monitor source directories, rebuild a game module, validate the
resulting shared library, and replace the behavior of existing state instances
while preserving their internal data.

Game-module hot reload is independent of asset hot reload and is intended
primarily for development builds.

## Platform Support

| Platform | Build Verification | Runtime Verification |
| -------- | ------------------ | -------------------- |
| Windows  | Verified           | Verified             |
| Linux    | Verified           | Verified             |
| macOS    | Verified           | Pending              |

macOS compilation has been verified through continuous integration, but runtime
behavior has not yet been validated on physical macOS hardware.

## Prerequisites

Before enabling game-module hot reload:

- Flint must be compiled with `FLINT_ENABLE_CODE_HOT_RELOAD`.
- Flint must be built as a shared library.
- The game module must be built as a shared library.
- The application and module must use compatible engine headers, compilers,
  architectures, and runtime libraries.
- The initial game module must exist before the application starts.
- The configured build executable must be accessible to the application.
- The application must have permission to create module shadow copies in its
  application base directory.

Flint's provided Debug CMake configuration enables code hot reload and builds
the engine as a shared library.

The Release configuration disables code hot reload.

Code hot reload is disabled at runtime by default, even when compile-time
support is available.

## Architecture

A hot-reload-enabled project separates the application executable from its
reloadable game module.

\dot digraph GameModuleArchitecture { graph [rankdir=TB, fontname="Helvetica",
nodesep=0.5]; node [shape=box, style=rounded, fontname="Helvetica"]; edge
[fontname="Helvetica", fontsize=10];

application [label="Application Executable"]; engine [label="Flint Shared
Library"]; module [label="Game Module"]; states [label="Existing State
Instances"]; source [label="Game State Source Files"]; build [label="Build
System"];

application -> engine; module -> engine; engine -> module [label="Load and
Validate"]; engine -> states [label="Own and Dispatch"]; module -> states
[label="Replace Behavior"]; source -> build; build -> module [label="Rebuild"];
} \enddot

The application executable owns the application lifecycle and provides the
initial state instances.

The game module provides replacement behavior for registered state types.

Both the application executable and the game module link against the same shared
Flint runtime.

## Project Structure

A CMake project using the installed Flint SDK can organize its source files as
follows:

```text
Game/
├── assets/
├── src/
│   ├── main.cpp
│   ├── states/
│   │   ├── example-state.h
│   │   └── example-state.cpp
│   └── module/
│       └── game-module.cpp
└── CMakeLists.txt
```

The project contains two build targets.

| Target       | Purpose                                             |
| ------------ | --------------------------------------------------- |
| `Game`       | Application executable                              |
| `GameModule` | Shared library containing reloadable state behavior |

The initial state implementation is compiled into the application executable and
the game module.

This allows the application to construct its own state instances while the
module provides replacement behavior operations.

The module entry point is compiled exclusively into the shared library target.

## Module Naming

Flint resolves the game module filename using `ApplicationConfig::appName`,
followed by the `Module` suffix and the platform-specific shared library
extension.

For an application named `Game`:

| Platform | Module Filename    |
| -------- | ------------------ |
| Windows  | `GameModule.dll`   |
| Linux    | `GameModule.so`    |
| macOS    | `GameModule.dylib` |

The module must be located in the application base directory returned by
`SDL_GetBasePath()`.

For a regular executable, this is normally the executable's directory.

Application bundles may have a different base directory. Ensure the module is
placed in the directory used by SDL when packaging a macOS application bundle.

On platforms that automatically prefix shared libraries with `lib`, disable the
prefix for the game module.

## Configuring the CMake Project

The following example assumes that Flint has been installed as a Debug SDK.

See [Getting Started](getting-started.md) for instructions on building and
installing the engine.

Create `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.25)

project(Game LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/bin"
)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/bin"
)

set(GAME_STATE_SOURCES
        src/states/example-state.cpp
)

add_executable(Game
        src/main.cpp
        ${GAME_STATE_SOURCES}
)

target_link_libraries(Game PRIVATE Flint::Flint)

add_library(GameModule SHARED
        src/module/game-module.cpp
        ${GAME_STATE_SOURCES}
)

target_link_libraries(GameModule PRIVATE Flint::Flint)

set_target_properties(GameModule PROPERTIES
        PREFIX ""
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
)

add_dependencies(Game GameModule)

flint_stage_runtime_dependencies(Game)
```

The `GameModule` target disables the default shared library prefix.

Hidden symbol visibility helps isolate module implementation symbols on
supported compilers. The module entry point remains explicitly exported.

The application depends on the module target to ensure that the initial module
is built before the application is launched.

On Windows, `flint_stage_runtime_dependencies()` stages the known runtime DLLs
next to the application executable.

On Linux and macOS, the installed shared libraries must be accessible through
the operating system's runtime loader.

This example uses a single-configuration Ninja build. Other generators may
require adjustments to output directories, configuration selection, and runtime
dependency staging.

## Defining a Reloadable State

Create `src/states/example-state.h`:

```cpp
#pragma once

#include <flint/core/state.h>

class ExampleState final : public Flint::State {
  public:
    void handleInput(Flint::IWindow &window) override;

    void update(float deltaTime) override;

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override;

  private:
    float m_elapsedTime = 0.0f;
    float m_nextLogTime = 1.0f;
};
```

Create `src/states/example-state.cpp`:

```cpp
#include "example-state.h"

#include <flint/core/log.h>

void ExampleState::handleInput(Flint::IWindow &window) {
  window.pollEvents([](const Flint::AppEvent &) {
  });
}

void ExampleState::update(float deltaTime) {
  m_elapsedTime += deltaTime;

  if (m_elapsedTime >= m_nextLogTime) {
    FLINT_APP_INFO("Elapsed seconds: {}", m_elapsedTime);

    m_nextLogTime += 1.0f;
  }
}

void ExampleState::render(Flint::GPURenderer & /*renderer*/,
                          Flint::IWindow & /*window*/) {
}
```

This state maintains an elapsed-time counter and periodically reports its value
through the application logger.

Changes to the implementation of `update()` can be reloaded without resetting
the existing counter.

## Defining the Game Module

The game module exposes its state types through the `FLINT_DEFINE_GAME_MODULE`
macro.

Create `src/module/game-module.cpp`:

```cpp
#include <flint/core/game-module.h>

#include "../states/example-state.h"

FLINT_DEFINE_GAME_MODULE(ExampleState);
```

Additional concrete state types can be registered as arguments to the macro:

```cpp
FLINT_DEFINE_GAME_MODULE(
    MainMenuState,
    GameplayState,
    PauseState
);
```

The macro generates the exported C-linkage `flintGetGameModule()` entry point.

The entry point returns a `Flint::GameModule` descriptor containing:

- The game module ABI version.
- A pointer to the state operation table.
- The number of entries in the operation table.

The operation table is generated and owned by `Flint::GameModuleStorage`.

Define `FLINT_DEFINE_GAME_MODULE` exactly once in each game module.

## Application Configuration

Enable code hot reload through `Flint::CodeHotReloadConfig` before constructing
the application.

Create `src/main.cpp`:

```cpp
#include <flint/core/application.h>

#include "states/example-state.h"

#include <filesystem>
#include <memory>

class Game final : public Flint::Application {
  public:
    explicit Game(const Flint::FlintConfig &config)
      : Application(config) {
    }

  protected:
    void onInit() override {
      getStateManager().registerStateType<ExampleState>();
    }

    std::unique_ptr<Flint::State> createInitialState() override {
      return std::make_unique<ExampleState>();
    }
};

int main() {
  Flint::FlintConfig config;

  config.app.appName = "Game";
  config.app.windowTitle = "Flint Hot Reload Example";
  config.app.assetRoot = "assets";

#if defined(FLINT_ENABLE_CODE_HOT_RELOAD)
  config.codeHotReload.enabled = true;

  config.codeHotReload.watchDirectories = {
      "src/states",
      "src/module",
  };

  config.codeHotReload.buildCommand = {
      .executable = "cmake",
      .arguments = {
          "--build",
          "build/debug",
          "--config",
          "Debug",
          "--target",
          "GameModule",
      },
      .workingDirectory = std::filesystem::current_path(),
      .completion = Flint::ProcessCompletion::ProcessTree,
  };
#endif

  Game game(config);

  game.run();

  return 0;
}
```

This configuration monitors only the reloadable game state and module source
directories.

The application entry point is not monitored because changes to
application-owned code require restarting the application.

The build command rebuilds the `GameModule` target rather than the complete
application.

The example expects the application to be launched from the project root so that
its working directory resolves correctly.

### Registering State Types

The application registers its concrete state types during `onInit()`:

```cpp
getStateManager().registerStateType<ExampleState>();
```

Registered operations provide the default behavior implementation.

Once a compatible module is loaded, module-provided operations take precedence
over registered operations.

See [State Management](state-management.md).

## Building and Running the Example

From the project root, configure the project against the installed Debug SDK:

```sh
cmake -S . -B build/debug -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH=/path/to/flint/install/debug
```

On Windows, use the appropriate path to the installed SDK and a compiler
environment compatible with that SDK.

Build the application and its initial game module:

```sh
cmake --build build/debug
```

The resulting output directory contains:

```text
build/debug/bin/
├── Game
└── GameModule.so
```

Executable and shared library extensions vary by platform.

Launch the application from the project root.

### Windows

```powershell
.\build\debug\bin\Game.exe
```

### Linux and macOS

```sh
./build/debug/bin/Game
```

Once initialized, Flint reports that code hot reload is active.

The application should periodically log the state's elapsed-time value.

### Performing a Reload

While the application is running, modify the logging message inside
`ExampleState::update()`:

```cpp
FLINT_APP_INFO("Reloaded elapsed seconds: {}", m_elapsedTime);
```

Save the source file.

Flint detects the modification, rebuilds the game module, and attempts to load
the replacement generation.

After a successful reload, the new logging message appears while the
elapsed-time counter continues from its existing value.

The original state instance has not been reconstructed.

## Source Monitoring

Flint periodically scans the directories configured through
`CodeHotReloadConfig::watchDirectories`.

The following file extensions are monitored:

- `.cpp`
- `.cc`
- `.cxx`
- `.h`
- `.hpp`
- `.inl`

Directories are scanned recursively.

Flint detects new files, removed files, and changes to existing file
modification times.

Source modifications are briefly debounced before launching a build, allowing
related changes to be grouped together.

The first directory scan establishes the initial set of monitored files without
triggering a build.

### Excluding Sources

Files and directories configured through `CodeHotReloadConfig::excludePaths` are
excluded from monitoring.

```cpp
config.codeHotReload.watchDirectories = {
    "src",
};

config.codeHotReload.excludePaths = {
    "src/main.cpp",
    "src/application",
};
```

Exclude source files that belong exclusively to the application executable.

Changes to application initialization, engine configuration, or other non-module
behavior require rebuilding and restarting the application.

### Path Resolution

Relative watch and exclusion paths are resolved against the build command's
working directory.

If the configured working directory is empty, Flint uses the application's
current working directory.

An explicitly configured absolute project path can be used when launching the
application from different directories.

Automatic source builds require at least one watch directory and a configured
build executable.

### Build System Integration

Flint is not limited to CMake.

Any compatible build system can be used if it can rebuild the game module
through an external command.

Examples include:

- CMake.
- Ninja.
- Make.
- MSBuild.
- Xcodebuild.

Configure the executable, arguments, and working directory according to the
selected build system.

## External Builds

Automatic source monitoring is optional.

Code hot reload can be enabled without configuring watch directories or a build
command.

```cpp
config.codeHotReload.enabled = true;
```

Flint monitors the original game module library for modification-time changes.

The module can then be rebuilt manually through an IDE or an external build
process.

For the CMake example:

```sh
cmake --build build/debug --target GameModule
```

This mode is useful when the application should not manage or launch build
processes itself.

## Process Completion

`Flint::ProcessCommand` describes the external build command.

| Member             | Purpose                              |
| ------------------ | ------------------------------------ |
| `executable`       | Executable name or path              |
| `arguments`        | Arguments supplied to the executable |
| `workingDirectory` | Initial process working directory    |
| `completion`       | Process completion policy            |

Flint provides two completion policies.

| Policy        | Behavior                                                                           |
| ------------- | ---------------------------------------------------------------------------------- |
| `ProcessTree` | Waits for the root process and all tracked descendants to exit                     |
| `RootProcess` | Completes when the root process exits and terminates remaining tracked descendants |

`ProcessTree` is the default completion policy.

It is appropriate for build tools that terminate their child processes when the
build finishes.

Build tools that retain background worker processes after completion may require
the `RootProcess` policy.

For example, an MSBuild-based configuration can use:

```cpp
config.codeHotReload.buildCommand.completion =
    Flint::ProcessCompletion::RootProcess;
```

The root process must reliably communicate build completion before this policy
is used.

## Reload Lifecycle

Code hot reload initializes during `Application::run()`, after `onInit()` and
before creation of the initial state.

Flint initially loads and validates the game module before installing its state
operation table.

If initialization fails, Flint logs the error and continues without game-module
hot reload.

When automatic source monitoring is enabled, the reload process follows the
sequence below.

\dot digraph ReloadLifecycle { graph [rankdir=TB, fontname="Helvetica",
nodesep=0.5]; node [shape=box, style=rounded, fontname="Helvetica"]; edge
[fontname="Helvetica", fontsize=10];

detect [label="Detect Source Changes"]; build [label="Build Game Module"];
success [label="Build Successful?", shape=diamond]; changed [label="Detect
Updated Library"]; shadow [label="Prepare Shadow Copy"]; load [label="Load
Pending Generation"]; validate [label="Module Compatible?", shape=diamond];
commit [label="Commit New Generation"]; install [label="Install State
Operations"]; reject [label="Reject Pending Generation"]; existing
[label="Continue Using Current Generation"];

detect -> build; build -> success; success -> changed [label="Yes"]; success ->
existing [label="No"];

changed -> shadow; shadow -> load; load -> validate;

validate -> commit [label="Yes"]; validate -> reject [label="No"];

commit -> install; reject -> existing; } \enddot

A failed build or rejected module does not replace the currently active module
generation.

Additional source changes detected while a build is running can schedule a
subsequent build.

When automatic building is enabled, module reload processing is suspended while
the build is pending, running, or failed.

Temporary failures while accessing or loading a pending module may be retried.

A module rejected by compatibility validation is not retried until a new
modification of the original library is detected.

### Shadow Copies

`Flint::GameModuleLoader` loads a shadow copy of the game module rather than
loading the original library directly.

This allows build tools to replace the original module while the application
continues using an already loaded generation.

For example:

```text
GameModule.dll
GameModule_12345_1.dll
GameModule_12345_2.dll
GameModule_12345_3.dll
```

Shadow filenames include the application process identifier and generation
number.

Each successful reload promotes a pending generation to the active generation.

Previously active generations are retained until shutdown.

### Application Update Ordering

During the main application loop, code hot reload processing occurs after the
application update hook and before the active state's simulation update.

Newly installed state operations can therefore participate in state updates and
rendering immediately after a successful reload.

See [Architecture and Lifecycle](architecture.md) for the complete frame
execution order.

## State Operation Dispatch

`Flint::StateOps` describes the behavior operations associated with a concrete
state type.

The operation table includes:

- Input handling.
- Simulation updates.
- Rendering.
- State entry callbacks.
- State exit callbacks.
- State type identifier.
- State size and alignment.

`Flint::StateManager` resolves state operations in the following order:

1. Game-module-provided operations.
2. Registered default operations.
3. Normal C++ virtual dispatch.

When a replacement module is accepted, Flint installs its operation table
without reconstructing existing state instances.

State-owned data remains intact.

Hot reload changes the operations dispatched through the state manager. It does
not replace every function call, callback, or virtual function table reference
throughout the application.

Direct calls outside the state operation dispatch mechanism may continue using
code from the application or an earlier module generation.

## Safety and Compatibility

Game-module hot reload does not provide unrestricted binary compatibility
between module generations.

The feature is intended for development-time iteration on compatible state
implementations.

### Module Validation

A replacement module is rejected when:

- The exported module entry point cannot be resolved.
- The entry point returns an invalid descriptor.
- The game module ABI version does not match.
- Required state operations are missing.
- A state operation table contains null callbacks.
- Duplicate state type identifiers are detected.
- A required module-provided state type is missing.
- An existing or queued state cannot be safely adopted.
- The size or alignment of a required state type changes.

Flint validates both existing state instances and state instances associated
with queued transitions.

### State Layout Compatibility

Changing the memory layout of a state can invalidate compatible access to
previously constructed instances.

For example:

```cpp
class ExampleState final : public Flint::State {
  private:
    float m_elapsedTime = 0.0f;
    float m_nextLogTime = 1.0f;
};
```

Adding, removing, or rearranging members changes the state's implementation
contract.

@warning Matching state size and alignment do not guarantee compatible memory
layouts.

Changes to member ordering, member types, inheritance, or other representation
details may not be detected.

Rebuild the application and restart it after changing state layouts, even if
Flint accepts a replacement module.

### Reloadable Changes

| Change                                  | Recommended Action  |
| --------------------------------------- | ------------------- |
| State input handling logic              | Hot reload          |
| State simulation update logic           | Hot reload          |
| State rendering logic                   | Hot reload          |
| State lifecycle callback implementation | Hot reload          |
| State constructors or initialization    | Restart             |
| State member variables or memory layout | Rebuild and restart |
| State inheritance                       | Rebuild and restart |
| Application initialization              | Rebuild and restart |
| Application-owned behavior              | Rebuild and restart |
| Flint engine implementation             | Rebuild and restart |
| Game module ABI                         | Rebuild and restart |

Changes to lifecycle callback implementations do not automatically invoke those
callbacks during a reload.

Existing state constructors are not rerun when a module is replaced.

### Callback Lifetimes

Application objects may retain callbacks, function pointers, or other references
to code belonging to a loaded module.

Installing replacement state operations does not automatically replace these
references.

Applications remain responsible for managing callback lifetimes and ensuring
that objects do not reference module code after the associated library is
unloaded.

### Retained Module Generations

Previous game module generations remain loaded until application shutdown.

Existing state instances may still reference destructors, virtual function
tables, or other code belonging to earlier module generations.

Unloading those generations prematurely could invalidate these references.

Long development sessions may therefore accumulate loaded module generations and
their associated shadow-copy files.

Restarting the application releases these resources during normal shutdown.

### ABI Guarantees

The game module ABI version identifies the module interface expected by the
engine.

It does not guarantee compatibility between different compilers, compiler
versions, build configurations, engine versions, or state memory layouts.

State type identifiers are also compiler-dependent.

@warning Game-module hot reload is a development feature. It does not provide a
stable binary plugin ABI.

## Shutdown

During normal application shutdown, Flint:

1. Invokes `Application::onShutdown()`.
2. Stops source monitoring and releases managed build processes.
3. Clears existing state instances and pending state transitions.
4. Unloads pending, active, and retired module generations.
5. Attempts to remove their associated shadow-copy files.

Applications should release their own module-dependent objects and callbacks
before the associated libraries are unloaded.

The application's `onShutdown()` callback runs before the hot-reload host shuts
down.

## Troubleshooting

| Problem                                      | Possible Cause                                                                       |
| -------------------------------------------- | ------------------------------------------------------------------------------------ |
| Hot reload does not initialize               | Runtime configuration is disabled or the engine was built without hot-reload support |
| Initial module is missing                    | Incorrect module filename or output directory                                        |
| Module cannot be loaded                      | Incompatible architecture, toolchain, or missing shared libraries                    |
| Source changes are ignored                   | Incorrect watch paths, excluded files, or unsupported file extensions                |
| Build does not start                         | Build executable is unavailable or the working directory is incorrect                |
| Build completes but behavior does not change | Incorrect module output path or behavior is not dispatched through state operations  |
| Module entry point is missing                | `FLINT_DEFINE_GAME_MODULE` was not compiled into the shared library                  |
| ABI mismatch                                 | Application and module were built against incompatible engine headers                |
| State operations are rejected                | Required state type or state layout is incompatible                                  |
| Memory usage increases across reloads        | Previous module generations remain loaded until shutdown                             |

Consult Flint's engine logs for additional information when a build or reload
fails.

## Related API

- \ref Flint::CodeHotReloadConfig
- \ref Flint::ProcessCommand
- \ref Flint::ProcessCompletion
- \ref Flint::GameModuleLoader
- \ref Flint::GameModule
- \ref Flint::GameModuleStorage
- \ref FLINT_DEFINE_GAME_MODULE
- \ref Flint::StateOps
- \ref Flint::StateOpsRegistry
- \ref Flint::StateManager

## Further Reading

- [Getting Started](getting-started.md)
- [Architecture and Lifecycle](architecture.md)
- [State Management](state-management.md)
- [Asset Management](assets.md)
