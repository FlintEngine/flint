# Architecture and Lifecycle {#architecture}

## Overview

Flint is a modular 2D game engine built on SDL3.

Its architecture separates application orchestration, platform integration,
rendering, resource management, game states, audio, and user interfaces.

Flint provides the underlying runtime infrastructure without requiring a
particular entity-component system or scene representation. Applications are
responsible for organizing their game objects, simulation, and gameplay systems.

## Engine Architecture

`Flint::Application` serves as the central orchestrator of the engine's runtime
systems.

```text
Flint::Application
├── IWindow / SdlWindow
├── GPURenderer
├── AssetManager
├── IAssetLoader
├── StateManager
├── Audio
├── UISystem
├── UICanvas
└── Code Hot Reload Host (optional)
```

The application coordinates these systems throughout initialization, frame
execution, and shutdown.

### Responsibility Boundaries

| Subsystem           | Responsibility                                              |
| ------------------- | ----------------------------------------------------------- |
| Application         | Runtime initialization and lifecycle orchestration          |
| Window              | Native window management and platform events                |
| Input               | Global keyboard and gamepad state management                |
| Graphics            | GPU resources, draw execution, and presentation             |
| Resource Management | Asset access, caching, and asset hot reload                 |
| State Management    | State ownership, transitions, and lifecycle dispatch        |
| Audio               | Sound playback and audio resource management                |
| UI                  | Interface trees, layout, event routing, and rendering       |
| Code Hot Reload     | Dynamic game-module loading and compatible code replacement |

## Application Lifecycle

The application lifecycle consists of initialization, frame execution, and
shutdown.

### Initialization

Constructing a `Flint::Application` initializes the engine's runtime systems
using the supplied `FlintConfig`.

The initialization sequence is:

1. Store the application configuration and establish the asset loader.
2. Initialize logging and SDL application metadata.
3. Resolve the graphics backend.
4. Initialize SDL and the configured subsystems.
5. Create the native window.
6. Create the GPU renderer and initialize its pipelines.
7. Create the asset manager.
8. Create the UI canvas and initialize optional font resources.
9. Configure display scaling and GPU presentation mode.
10. Initialize audio playback and detect controllers, when enabled.
11. Perform initial renderer setup and register global event handlers.

Once construction succeeds, the application's runtime systems are available for
use.

### Starting the Application

Calling `Application::run()` begins application execution.

Flint performs the following operations:

1. Invoke `onInit()`.
2. Initialize game-module hot reload, if enabled and supported.
3. Call `createInitialState()`.
4. Install the initial state and invoke its `onEnter()` callback.
5. Show the application window.
6. Enter the main application loop.

`onInit()` allows applications to configure engine systems and prepare resources
before the initial game state is created.

### Main Application Loop

The following diagram illustrates the normal frame execution order.

\dot digraph ApplicationLoop { graph [ rankdir=TB, nodesep=0.5, ranksep=0.5,
fontname="Helvetica" ];

```
node [
    shape=box,
    style=rounded,
    fontname="Helvetica"
];

edge [
    fontname="Helvetica",
    fontsize=10
];

start [label="Main Loop", shape=oval];

running [label="Window open?", shape=diamond];
delta [label="Calculate Delta Time"];
state [label="Active state?", shape=diamond];

subgraph cluster_input {
    label="Input and Transitions";
    style=rounded;

    input [label="State::handleInput()"];
    transitions [label="Apply State Transitions"];

    input -> transitions;
}

active [label="Active state?", shape=diamond];

subgraph cluster_update {
    label="Update";
    style=rounded;

    appUpdate [label="Application::onUpdate()"];
    reload [label="Process Code Hot Reload"];
    stateUpdate [label="State::update()"];
    assets [label="AssetManager::update()"];

    appUpdate -> reload -> stateUpdate -> assets;
}

renderCheck [
    label="Not minimized and\nGPU frame acquired?",
    shape=diamond
];

subgraph cluster_render {
    label="Rendering";
    style=rounded;

    render [label="State::render()"];
    ui [label="Prepare UI"];
    draw [label="Execute Draw Queue"];
    present [label="Submit and Present"];

    render -> ui -> draw -> present;
}

idle [label="Brief Delay"];
pacing [label="Apply Optional Frame Rate Limit"];
shutdown [label="Application::onShutdown()", shape=oval];

start -> running;
running -> delta [label="Yes"];
running -> shutdown [label="No"];

delta -> state;
state -> input [label="Yes"];
state -> shutdown [label="No"];

transitions -> active;
active -> appUpdate [label="Yes"];
active -> shutdown [label="No"];

assets -> renderCheck;

renderCheck -> render [label="Yes"];
renderCheck -> idle [label="No"];

present -> pacing;
idle -> pacing;

pacing -> running [constraint=false];
```

} \enddot

The loop continues while the application window remains open and an active game
state exists.

Rendering is skipped when the application is minimized or a GPU frame cannot be
acquired.

#### Delta Time

Flint calculates delta time using SDL's high-resolution performance counter.

Delta time represents elapsed time in seconds between iterations of the
application loop and is clamped to a maximum of 0.25 seconds to limit large
simulation steps caused by interruptions or application stalls.

Flint uses variable time steps. Applications requiring fixed-step simulation
must implement their own fixed-step accumulator.

#### Frame Pacing

Frame pacing is controlled through `config.engine.presentMode` and
`config.engine.maxFPS`.

The presentation mode controls GPU frame presentation behavior, while `maxFPS`
provides an optional application-level frame rate limit.

A value of zero or less disables the explicit frame rate limit.

### Shutdown

When the main application loop exits normally, Flint invokes `onShutdown()`.

If game-module hot reload is active, associated game states are cleared before
the module is unloaded.

Exiting `Application::run()` does not automatically release the application's
runtime systems. These systems are released when `Application::close()` is
called explicitly or through the application destructor.

Applications should use `onShutdown()` to stop background tasks and release
application-owned resources that depend on engine systems.

## Subsystem Interactions

### State Management

`Flint::StateManager` owns the application state stack and dispatches input,
update, and rendering callbacks to the active state.

Queued state transitions are processed at a defined point in the application
loop, after input handling and before application and state updates.

See [State Management](state-management.md).

### Platform and Input

`Flint::IWindow` abstracts native window operations, while `Flint::SdlWindow`
provides the SDL3-backed implementation.

During event polling, SDL events are translated into `Flint::AppEvent` instances
and dispatched to global event listeners before reaching the
application-provided event handler.

The application uses global events to coordinate window behavior, input state,
display scaling, and UI event routing.

Applications must poll window events through the active state's `handleInput()`
implementation to ensure window events, global event handlers, and UI input are
processed.

See [Input and Window](input-and-window.md).

### Graphics

`Flint::GPURenderer` owns the GPU device and coordinates the engine's rendering
pipelines.

Game states submit drawables during their rendering callbacks. The application
then integrates UI rendering, executes the render queue, and presents the
completed frame.

See [Rendering](rendering.md).

### Resource Management

Flint separates raw asset access from resource creation and caching.

`Flint::IAssetLoader` provides access to asset data and revision information.

`Flint::AssetManager` uses the asset loader and the renderer-owned GPU device to
create and cache textures, while coordinating asset hot reload.

Applications can provide custom asset loaders without changing the rendering or
resource management interfaces.

### User Interface

Flint separates retained UI management from rendering.

`Flint::UISystem` manages named UI contexts and routes events to the active
context.

The active context provides its rendering work through `Flint::UICanvas`, which
integrates UI geometry and text into the renderer's draw queue.

Interfaces can be constructed programmatically or loaded from Flint Markup
Language (FLML) documents.

### Hot Reload

Flint provides two independent hot reload mechanisms:

- Asset hot reload, coordinated by the asset manager.
- Game-module hot reload, coordinated by the application.

Both mechanisms are integrated into the application loop.

Game-module hot reload validates module ABI compatibility and registered state
operations before accepting a replacement module.

## Ownership and Resource Lifetimes

Flint uses C++ resource ownership mechanisms to manage its runtime systems.

| Resource                                 | Owner                 |
| ---------------------------------------- | --------------------- |
| Native SDL window                        | SdlWindow             |
| GPU device and rendering pipelines       | GPURenderer           |
| Default asset loader                     | Application           |
| Custom asset loader                      | Consuming application |
| Cached GPU textures                      | AssetManager          |
| Game states                              | StateManager          |
| UI contexts                              | UISystem              |
| UI node trees and context-owned textures | UIContext             |
| UI rendering buffers and font caches     | UICanvas              |
| Audio tracks and sound data              | Audio                 |

Application subsystem accessors return references to existing engine-owned
systems rather than transferring ownership.

Applications must observe the following lifetime requirements:

- Externally supplied asset loaders must remain alive for the lifetime of the
  application.
- GPU resources must be released before their associated GPU device is
  destroyed.
- References to engine-owned resources must not be used after their owner has
  been destroyed.
- Application-owned resources that depend on engine systems should be released
  before engine shutdown.

## Threading

Flint coordinates its primary runtime systems on the application thread.

Applications should construct and run `Flint::Application` on the main thread.

Unless explicitly documented otherwise, operations involving window events,
state transitions, renderer submissions, resource mutations, and UI trees should
be performed on that thread.

Applications may introduce worker threads for independent CPU-side tasks.
Results must be synchronized before being applied to engine-owned systems.

Flint does not provide a general thread-safety guarantee for its public
interfaces.

## Error Handling

Flint reports runtime information and errors through its logging system.

Failures during SDL or TrueType font initialization are reported through C++
exceptions.

Audio initialization failures are non-fatal and allow the application to
continue running without audio playback.

Other failures may be reported through return values, exceptions, or log
messages.

Applications should handle errors according to the contract of the individual
API being used.

## Further Reading

- [Getting Started](getting-started.md)
- [State Management](state-management.md)
- [Input and Window](input-and-window.md)
- [Rendering](rendering.md)
