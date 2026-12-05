# Game Module Hot Reload {#game-module-hot-reload}

## Overview

Game Module Hot Reload (HMR) brings code hot reloading to the
development environment of Flint-powered projects, reducing the need
to restart a running application after modifying game state behavior.

When changes are detected in monitored source directories, Flint can
automatically rebuild the game module, validate the resulting shared
library, and update the behavior of existing state instances.

Code hot reloading is separate from asset hot reloading and is intended
primarily for development builds.

## Platform support

| Platform | Build verification | Runtime verification |
|----------|--------------------|----------------------|
| Windows  | Verified           | Verified             |
| Linux    | Verified           | Verified             |
| macOS    | Verified           | Pending              |

macOS compilation has been verified through CI, but runtime behavior
has not yet been validated on physical macOS hardware.

## Prerequisites

Before enabling code hot reloading:

- Flint must be compiled with `FLINT_ENABLE_CODE_HOT_RELOAD`.
- The game module must be built as a shared library.
- The application and game module must use compatible engine headers,
  compiler settings, architecture, and runtime libraries.
- The initial game module must be available before the application starts.
- The configured build executable must be accessible to the application.

Flint's provided Premake configuration enables code hot reloading in
Debug builds.

## Project structure

A project using game module hot reloading can organize its source
files as follows:

```text
Game/
├── src/
│   ├── main.cpp
│   ├── game.cpp
│   ├── game.h
│   ├── states/
│   │   ├── example-state.cpp
│   │   └── example-state.h
│   └── module/
│       └── game-module.cpp
└── premake5.lua
```

The project contains two build targets:

- `Game`: The application executable.
- `GameModule`: The shared library containing reloadable game state
  implementations and the module entry point.

Both targets must use compatible state definitions and link against
the same shared Flint runtime in Debug builds.

The module entry point should only be compiled into the shared
library target.

## Module naming

Flint resolves the game module filename using
`ApplicationConfig::appName`, followed by the `Module` suffix and the
platform-specific shared library extension.

For an application named `Game`:

| Platform | Module filename    |
|----------|--------------------|
| Windows  | `GameModule.dll`   |
| Linux    | `GameModule.so`    |
| macOS    | `GameModule.dylib` |

The module must be located in the application base directory returned
by `SDL_GetBasePath()`.

On platforms that automatically prefix shared libraries with `lib`,
the prefix must be disabled for the game module.

## Example setup

### Application configuration

Enable code hot reloading through Flint::CodeHotReloadConfig before
constructing the application.

The following example assumes that the project uses Premake-generated
build files and that its application class is named `Game`.

`src/main.cpp`

```cpp
#include "flint/core/config.h"
#include "flint/core/log.h"
#include "game.h"

int main() {
  Flint::FlintConfig config{};
  config.app.appName = "Game";

#if !defined(NDEBUG)
  config.codeHotReload.enabled = true;

  config.codeHotReload.watchDirectories = {
      "src",
  };

  config.codeHotReload.excludePaths = {
      "src/main.cpp",
      "src/game.cpp",
      "src/game.h",
  };

  #ifdef _WIN32
  config.codeHotReload.buildCommand = {
      .executable = "msbuild",
      .arguments = {
          "GameModule.vcxproj",
          "/p:Configuration=Debug",
          "/p:Platform=x64",
          "/p:BuildProjectReferences=false",
          "/p:PreferredToolArchitecture=x64",
          "/m",
      },
      .workingDirectory = "../../",
      .completion = Flint::ProcessCompletion::RootProcess,
  };
  #elif defined(__linux__)
  config.codeHotReload.buildCommand = {
      .executable = "make",
      .arguments = {"config=debug", "GameModule"},
      .workingDirectory = "../../",
  };
  #elif defined(__APPLE__)
  config.codeHotReload.buildCommand = {
      .executable = "xcodebuild",
      .arguments = {
          "-project",
          "GameModule.xcodeproj",
          "-configuration",
          "Debug",
          "build",
      },
      .workingDirectory = "../../",
  };
  #endif
#endif

  Flint::Log::init(
      config.app.appName,
      config.logging.engineLevel,
      config.logging.applicationLevel
  );

  Game game(config);
  game.run();

  return 0;
}
```

The build commands shown above rebuild only the game module target
rather than the entire application.

@note The working directory in this example assumes that the
application's current working directory is two directory levels
below the project root. Adjust it to match your project layout.

### Defining the game module

The game module must expose its state types through the
FLINT_DEFINE_GAME_MODULE macro.

`src/module/game-module.cpp`

```cpp
#include "flint/core/game-module.h"
#include "../states/example-state.h"

FLINT_DEFINE_GAME_MODULE(ExampleState);
```

Additional concrete state types can be supplied as arguments to
the macro.

The macro generates the exported C-linkage `flintGetGameModule()`
entry point, which returns a Flint::GameModule descriptor containing:

- The game module ABI version.
- A pointer to the state operation table.
- The number of entries in the operation table.

The operation table is generated and owned by
Flint::GameModuleStorage.

@note FLINT_DEFINE_GAME_MODULE must be defined exactly once in
each game module.

## Source monitoring

Flint periodically scans the directories supplied through
`CodeHotReloadConfig::watchDirectories` for source file changes.

The following file extensions are monitored:

- `.cpp`
- `.cc`
- `.cxx`
- `.h`
- `.hpp`
- `.inl`

Directories are scanned recursively. Files and directories supplied
through `CodeHotReloadConfig::excludePaths` are ignored.

Relative watch and exclusion paths are resolved against the build
command's working directory.

If the working directory is empty, Flint uses the application's
current working directory.

Automatic builds require at least one watch directory and a
configured build executable.

### Excluding application sources

Source files belonging exclusively to the application executable
should be excluded from monitoring.

Changes to application initialization, engine configuration, or
other non-module code require rebuilding and restarting the
application.

### External builds

Automatic source monitoring is optional.

Code hot reloading can be enabled without configuring watch
directories or a build command:

```cpp
config.codeHotReload.enabled = true;
```

Flint will continue to monitor the game module library for changes,
allowing developers to rebuild the module manually through an IDE
or an external build process.

## Process completion

Flint::ProcessCommand defines the executable, arguments, working
directory, and completion policy used to rebuild the game module.

Two completion policies are available through
Flint::ProcessCompletion:

| Policy | Behavior |
|--------|----------|
| `ProcessTree` | Wait for the root process and all tracked descendants to exit. |
| `RootProcess` | Complete when the root process exits and terminate remaining tracked descendants. |

`ProcessTree` is the default completion policy.

The Windows MSBuild configuration in this example uses
`RootProcess` because MSBuild may retain worker processes after
the requested build has completed.

## Reload lifecycle

Code hot reloading is initialized during
Flint::Application::run(), after application initialization and
before the initial game state is created.

When a source change is detected, Flint performs the following
operations:

1. Detect changes in monitored source directories.
2. Launch the configured game module build command.
3. Wait for the build to complete successfully.
4. Detect the updated game module library.
5. Create and load a pending shadow-copy generation.
6. Resolve the exported `flintGetGameModule()` entry point.
7. Validate the ABI version and state operation table.
8. Commit or reject the pending generation.
9. Install the replacement state operations after a successful commit.

A failed build or rejected module does not replace the currently
active module generation.

Additional source changes detected during a build can trigger a
subsequent build.

### Shadow copies

Flint::GameModuleLoader loads a shadow copy of the game module
rather than loading the original library directly.

This allows build tools to replace the original library while the
application continues using the currently loaded generation.

Each successful reload creates a new module generation. Previous
generations are retained until shutdown.

### Application update ordering

During the main application loop, code hot reload processing occurs
after the application update hook and before the state simulation
update.

The relevant execution order is:

```text
State input handling
        |
Apply pending state transitions
        |
Application::onUpdate()
        |
Code hot reload processing
        |
StateManager::update()
        |
Asset updates
        |
State and UI rendering
```

This allows newly installed state operations to participate in
subsequent state updates and rendering without restarting the
application.

## State operation dispatch

Flint::StateOps describes the operations associated with a concrete
state type, including:

- Input handling.
- Simulation updates.
- Rendering.
- State entry callbacks.
- State exit callbacks.
- State type identification, size, and alignment.

Flint::StateManager dispatches state behavior through these operation
tables when available.

Module-provided operations take precedence over registered operations.
Virtual dispatch remains available as a fallback when no matching
operation table exists.

When a new module generation is accepted, the replacement operation
table is installed without recreating existing state instances.

Existing state data remains intact.

## Safety and limitations

Code hot reloading does not provide unrestricted binary compatibility
between game module generations.

### State layout compatibility

Flint validates replacement state operations against existing and
queued state instances.

Reloads are rejected when:

- The game module ABI version does not match.
- The exported module entry point or descriptor is invalid.
- The state operation table is malformed.
- Duplicate state type identifiers are detected.
- A required module-provided state type is missing.
- An existing or queued state cannot be safely adopted.
- The size or alignment of a required state type changes.

@warning Matching state size and alignment do not guarantee compatible
memory layouts. Changes to member ordering, member types, inheritance,
or other representation details may not be detected.

Restart the application after changing any state memory layout,
even if Flint accepts the replacement module.

### Reloadable and non-reloadable changes

| Change | Recommended action |
|--------|--------------------|
| State update logic | Hot reload |
| State rendering logic | Hot reload |
| State input handling | Hot reload |
| State lifecycle callback logic | Hot reload |
| State member variables | Restart |
| State inheritance or memory layout | Restart |
| Application initialization | Restart |
| Flint engine implementation | Rebuild and restart |
| Game module ABI changes | Rebuild and restart |

Changes to state lifecycle callback implementations do not cause
those callbacks to be invoked automatically during a reload.

### Retained module generations

Previous game module generations remain loaded until application
shutdown.

Existing state instances may still reference constructors,
destructors, virtual function tables, or other code belonging to
earlier module generations.

Unloading those generations prematurely could leave invalid code
references.

@note Long development sessions may accumulate loaded module
generations and shadow-copy files. Restarting the application
releases those generations during normal shutdown.

### ABI guarantees

The game module ABI version identifies the interface expected by
the current engine build.

It does not guarantee compatibility between arbitrary compiler
versions, build configurations, engine versions, or state layouts.

@warning Code hot reloading is a development feature and does not
provide a stable binary plugin ABI.

## Shutdown

During normal application shutdown, Flint:

1. Invokes `Application::onShutdown()`.
2. Stops source monitoring and terminates managed build processes.
3. Destroys existing and queued state instances.
4. Unloads pending, active, and retired module generations.
5. Attempts to remove their associated shadow-copy files.

Objects that depend on module code must be destroyed before the
corresponding library is unloaded.

## Troubleshooting

| Problem | Possible cause |
|---------|----------------|
| HMR does not initialize | Compile-time support is disabled or the initial module is missing. |
| Module cannot be loaded | Incorrect filename, output directory, architecture, or missing dependencies. |
| Source changes are ignored | Incorrect watch directories, exclusions, or unsupported file extensions. |
| Build fails to start | Build executable is unavailable or the working directory is incorrect. |
| Module entry point is missing | FLINT_DEFINE_GAME_MODULE was not compiled into the shared library. |
| ABI mismatch | The application and module were built against incompatible engine headers. |
| State operations are rejected | A required state type or its memory layout is incompatible. |

Consult Flint's engine logs for additional details when a build or
module reload fails.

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
- \ref Flint::Application

See also \ref state-management and \ref architecture.
