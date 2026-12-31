# State Management {#state-management}

## Overview

Flint provides a stack-based state management system for organizing application
behavior into independent states.

States can represent menus, gameplay, loading screens, pause overlays, or other
application-specific modes.

The state management system coordinates state ownership, lifecycle callbacks,
input processing, simulation updates, rendering, and transitions.

Flint does not impose a particular scene representation, entity-component
system, or gameplay architecture.

## State Architecture

State management is primarily composed of the following components.

| Component          | Responsibility                                               |
| ------------------ | ------------------------------------------------------------ |
| `State`            | Base interface for application states                        |
| `StateManager`     | Owns the state stack and processes transitions               |
| `StateOps`         | Describes lifecycle and behavior operations for a state type |
| `StateOpsRegistry` | Stores registered and game-module-provided state operations  |

`Flint::Application` owns a `StateManager`, which is accessible through
`Application::getStateManager()`.

## The State Stack

States are stored in a stack.

The state at the top of the stack is considered the active state.

```text
┌─────────────────────────────┐
│ Pause State                 │ ← Active
├─────────────────────────────┤
│ Gameplay State              │ ← Inactive
├─────────────────────────────┤
│ Main Menu State             │ ← Inactive
└─────────────────────────────┘
```

By default, only the active state receives input, simulation updates, and
rendering callbacks.

Inactive states remain alive while they are present in the stack, preserving
their internal data until they become active again or are removed.

This allows applications to temporarily suspend one state while another state is
active.

## Defining a State

Application states derive from `Flint::State`.

```cpp
#include <flint/core/state.h>

class GameState final : public Flint::State {
  public:
    void handleInput(Flint::IWindow &window) override {
      window.pollEvents([](const Flint::AppEvent &) {
        // Process game-specific events.
      });
    }

    void update(float deltaTime) override {
      (void)deltaTime;

      // Advance game simulation.
    }

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override {
      (void)renderer;
      (void)window;

      // Submit game drawables.
    }

    void onEnter() override {
      // Activate the state.
    }

    void onExit() override {
      // Deactivate the state.
    }
};
```

The `handleInput()`, `update()`, and `render()` methods must be implemented by
concrete states.

The `onEnter()` and `onExit()` lifecycle callbacks are optional.

## Initial State

Applications provide their initial state by overriding
`Application::createInitialState()`.

```cpp
std::unique_ptr<Flint::State> createInitialState() override {
  return std::make_unique<GameState>();
}
```

During `Application::run()`, Flint invokes `onInit()`, initializes game-module
hot reload when enabled, creates the initial state, and installs it in the state
stack.

The initial state's `onEnter()` callback is invoked before the main application
loop begins.

## State Registration

States can optionally register their concrete behavior operations with the state
manager.

```cpp
void onInit() override {
  getStateManager().registerStateType<GameState>();
}
```

Registration generates a `StateOps` table containing the state's type
identifier, size, alignment, and behavior callbacks.

Registration does not create or activate a state instance.

Unregistered states continue to work through normal C++ virtual dispatch.

State registration is particularly useful when integrating game-module hot
reload.

## State Transitions

The state manager supports five transition types.

| Transition | Behavior                                          | Requires a New State |
| ---------- | ------------------------------------------------- | -------------------- |
| `PUSH`     | Adds a state above the current state              | Yes                  |
| `POP`      | Removes the active state                          | No                   |
| `REPLACE`  | Replaces the active state                         | Yes                  |
| `CLEAR`    | Removes every state                               | No                   |
| `RESET`    | Removes every state and installs a new root state | Yes                  |

Transitions are identified by:

```cpp
Flint::StateManager::TransitionType
```

For convenience, applications can define an alias:

```cpp
using Transition = Flint::StateManager::TransitionType;
```

### Push

A push transition deactivates the current state and installs a new active state
above it.

```cpp
getStateManager().queueTransition(
    Transition::PUSH,
    std::make_unique<PauseState>()
);
```

The previous state remains in the stack and retains its data.

```text
Before                After

                      ┌───────────┐
                      │   Pause   │ ← Active
┌───────────┐         ├───────────┤
│ Gameplay  │   -->   │ Gameplay  │
└───────────┘         └───────────┘
```

### Pop

A pop transition removes and destroys the active state.

```cpp
getStateManager().queueTransition(
    Transition::POP,
    nullptr
);
```

If another state exists below it, that state becomes active again.

```text
Before                After

┌───────────┐
│   Pause   │
├───────────┤         ┌───────────┐
│ Gameplay  │   -->   │ Gameplay  │ ← Active
└───────────┘         └───────────┘
```

### Replace

A replace transition removes the active state and installs a new state in its
place.

```cpp
getStateManager().queueTransition(
    Transition::REPLACE,
    std::make_unique<GameState>()
);
```

States below the replaced state remain in the stack.

### Clear

A clear transition removes all states from the stack.

```cpp
getStateManager().queueTransition(
    Transition::CLEAR,
    nullptr
);
```

If the stack remains empty after pending transitions are processed, the main
application loop exits.

### Reset

A reset transition removes all existing states and installs a new root state.

```cpp
getStateManager().queueTransition(
    Transition::RESET,
    std::make_unique<MainMenuState>()
);
```

Reset is useful when returning to an initial application mode without preserving
previous states.

## Deferred Transitions

Applications should use `StateManager::queueTransition()` when requesting a
state change from a state callback.

Queued transitions are processed in first-in, first-out order when
`StateManager::applyTransitions()` is invoked.

`Flint::Application` automatically processes pending transitions after handling
input and before updating the active state.

\dot digraph StateTransitions { graph [rankdir=TB, fontname="Helvetica",
nodesep=0.4]; node [shape=box, style=rounded, fontname="Helvetica"]; edge
[fontname="Helvetica", fontsize=10];

input [label="Active State: handleInput()"]; queue [label="Queue Transition"];
apply [label="Apply Pending Transitions"]; active [label="Active State Exists?",
shape=diamond]; update [label="Application and State Updates"]; render
[label="Render Active State\nWhen GPU Frame Is Available"]; exit [label="Exit
Main Loop", shape=oval];

input -> queue [label="If Requested"]; input -> apply; queue -> apply; apply ->
active; active -> update [label="Yes"]; active -> exit [label="No"]; update ->
render; render -> input [constraint=false]; } \enddot

A transition requested during input handling can therefore be applied before the
simulation update of the same frame.

A transition requested during application updates, state updates, or rendering
is normally processed at the next transition point.

### Immediate Transitions

The state manager also exposes immediate stack operations.

| Method               | Operation                                                  |
| -------------------- | ---------------------------------------------------------- |
| `pushState()`        | Immediately pushes a state                                 |
| `popState()`         | Immediately removes the active state                       |
| `replaceState()`     | Immediately replaces the active state                      |
| `clearStates()`      | Immediately removes all states and pending transitions     |
| `resetStates()`      | Immediately clears the stack and installs a new root state |
| `applyTransitions()` | Immediately processes queued transitions                   |

Immediate operations should only be used at a point where the affected states
are not actively executing.

Removing a state from inside its own callback can destroy the object while its
method is still being executed.

Deferred transitions are the recommended approach during normal application
execution.

### Transition Ordering

Multiple queued transitions are processed in the order in which they were
requested.

A queued `CLEAR` or `RESET` does not discard transitions that were already
queued after it.

This differs from calling `clearStates()` or `resetStates()` directly, which
discards pending transitions.

Applications should avoid queueing conflicting transitions in response to a
single action.

## State Lifecycle

Each state has a lifecycle that is separate from its C++ object lifetime.

### Lifecycle Callbacks

| Method          | Purpose                                       |
| --------------- | --------------------------------------------- |
| Constructor     | Initialize the state instance                 |
| `onEnter()`     | Activate or reactivate the state              |
| `handleInput()` | Process input and window events               |
| `update()`      | Advance state-specific logic                  |
| `render()`      | Submit rendering work                         |
| `onExit()`      | Deactivate the state                          |
| Destructor      | Release resources owned by the state instance |

### Entering and Leaving States

When a state is pushed, the previous active state's `onExit()` callback is
invoked before the new state's `onEnter()` callback.

When a state is popped, its `onExit()` callback is invoked before destruction.
The newly revealed state's `onEnter()` callback is then invoked.

| Operation | Lifecycle Sequence                                         |
| --------- | ---------------------------------------------------------- |
| Push      | Previous state exits, new state enters                     |
| Pop       | Active state exits and is destroyed, previous state enters |
| Replace   | Active state exits and is destroyed, replacement enters    |
| Clear     | States exit and are destroyed from top to bottom           |
| Reset     | All states exit and are destroyed, new root state enters   |

`onEnter()` and `onExit()` can be invoked multiple times during a state's
lifetime.

They should not be treated as constructor and destructor replacements.

When the stack is cleared, even previously deactivated states receive `onExit()`
before being destroyed.

Lifecycle callbacks should therefore tolerate repeated activation and
deactivation.

### Input Handling

The active state must poll window events during its `handleInput()`
implementation.

```cpp
void handleInput(Flint::IWindow &window) override {
  window.pollEvents([](const Flint::AppEvent &event) {
    // Process input.
  });
}
```

Window event polling also allows Flint to process global window events, input
state, and UI events.

Failing to poll events can prevent the application from responding correctly to
window close requests and other input.

See [Input and Windows](input-and-window.md).

### Simulation Updates

The active state's `update()` method receives delta time in seconds.

```cpp
void update(float deltaTime) override {
  m_elapsedTime += deltaTime;
}
```

Flint uses a variable timestep and clamps the frame delta time to a maximum of 0.25
seconds.

Applications requiring fixed-step simulation should implement their own
accumulator and simulation stepping logic.

Inactive states do not receive automatic simulation updates.

### Rendering

The active state's `render()` method is invoked when Flint successfully begins a
GPU frame and the application is not minimized.

States submit rendering work using the supplied `GPURenderer`.

```cpp
void render(Flint::GPURenderer &renderer,
            Flint::IWindow &window) override {
  // Submit state-specific rendering work.
}
```

Applications using `Flint::Application` do not need to manage GPU frame
acquisition or presentation inside their states.

See [Rendering](rendering.md).

## Overlay States

By default, only the active state is rendered.

Some interfaces, such as pause menus, may need to display the states beneath
them without updating their simulation.

`StateManager::renderAllBelow()` renders the states beneath a specified state in
bottom-to-top order.

```cpp
void render(Flint::GPURenderer &renderer,
            Flint::IWindow &window) override {
  m_states.renderAllBelow(renderer, window, this);

  // Submit overlay drawables.
}
```

The supplied state is not rendered by `renderAllBelow()`.

Rendering underlying states does not reactivate them or invoke their input and
update callbacks.

Applications should avoid recursively rendering the same underlying states
through nested overlay render callbacks.

## State Transition Example

The following example demonstrates a gameplay state that can be temporarily
suspended by a pause state.

Pressing P pushes the pause state, while pressing Escape pops it and resumes
gameplay.

### Pause State

```cpp
#include <flint/core/application.h>
#include <flint/input/event.h>

#include <memory>

using Transition = Flint::StateManager::TransitionType;

class PauseState final : public Flint::State {
  public:
    explicit PauseState(Flint::StateManager &states)
      : m_states(states) {
    }

    void handleInput(Flint::IWindow &window) override {
      bool resume = false;

      window.pollEvents([&](const Flint::AppEvent &event) {
        if (event.type == Flint::EventType::KeyDown &&
            event.key.keycode == SDLK_ESCAPE) {
          resume = true;
        }
      });

      if (resume) {
        m_states.queueTransition(
            Transition::POP,
            nullptr
        );
      }
    }

    void update(float /*deltaTime*/) override {
    }

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override {
      m_states.renderAllBelow(renderer, window, this);

      // Submit pause overlay drawables here.
    }

    void onEnter() override {
      FLINT_APP_INFO("Paused");
    }

  private:
    Flint::StateManager &m_states;
};
```

The pause state does not advance gameplay simulation. It renders the underlying
state and can submit additional overlay rendering work.

### Gameplay State

```cpp
class GameState final : public Flint::State {
  public:
    explicit GameState(Flint::StateManager &states)
      : m_states(states) {
    }

    void handleInput(Flint::IWindow &window) override {
      bool pause = false;

      window.pollEvents([&](const Flint::AppEvent &event) {
        if (event.type == Flint::EventType::KeyDown &&
            event.key.keycode == SDLK_P) {
          pause = true;
        }
      });

      if (pause) {
        m_states.queueTransition(
            Transition::PUSH,
            std::make_unique<PauseState>(m_states)
        );
      }
    }

    void update(float deltaTime) override {
      m_elapsedTime += deltaTime;
    }

    void render(Flint::GPURenderer & /*renderer*/,
                Flint::IWindow & /*window*/) override {
      // Submit game drawables here.
    }

    void onEnter() override {
      FLINT_APP_INFO("Game active");
    }

    void onExit() override {
      FLINT_APP_INFO("Game inactive");
    }

  private:
    Flint::StateManager &m_states;
    float m_elapsedTime = 0.0f;
};
```

The gameplay state's elapsed time is preserved while the pause state is active.

When the pause state is removed, the existing gameplay instance resumes instead
of being reconstructed.

Both states collect transition requests during event polling to avoid queueing
multiple identical transitions in response to multiple events within the same
frame.

### Application Integration

Register the state types and provide the initial state inside the application's
implementation.

```cpp
class GameApplication final : public Flint::Application {
  public:
    explicit GameApplication(const Flint::FlintConfig &config)
      : Application(config) {
    }

  protected:
    void onInit() override {
      auto &states = getStateManager();

      states.registerStateType<GameState>();
      states.registerStateType<PauseState>();
    }

    std::unique_ptr<Flint::State> createInitialState() override {
      return std::make_unique<GameState>(getStateManager());
    }
};
```

The application continues to use Flint's normal input, update, rendering, and
shutdown lifecycle.

See [Getting Started](getting-started.md) for a complete application entry
point.

## Accessing Existing States

The state manager exposes several methods for inspecting the current state
stack.

### Active State

```cpp
auto *state = getStateManager().currentState();
```

The returned pointer refers to the active state or is null when the stack is
empty.

### State Below

```cpp
auto *previous = getStateManager().peekBelow(this);
```

This returns the state directly beneath the supplied state, or null if no such
state exists.

### Complete State Stack

```cpp
const auto &states = getStateManager().getStates();

for (const auto &state : states) {
  // Inspect each state.
}
```

States are returned in bottom-to-top order.

The state manager retains ownership of all state instances.

## UI Integration

States can coordinate their interfaces through the application-owned `UISystem`.

A state may activate a corresponding UI context when it becomes active and
deactivate it when it exits.

```cpp
void onEnter() override {
  m_uiSystem.setActiveContext("gameplay");
}

void onExit() override {
  m_uiSystem.clearActiveContext();
}
```

In this example, `m_uiSystem` is an externally supplied reference to the
application's UI system.

State transitions do not automatically create, destroy, or activate UI contexts.

Applications are responsible for coordinating state lifecycle callbacks with
their interface requirements.

See [UI and FLML](ui-and-flml.md).

## State Ownership and Lifetimes

The state manager owns state instances through `std::unique_ptr`.

Ownership is transferred when an instance is supplied to a queued transition or
an immediate stack operation.

A queued state instance is owned by the transition queue until the transition is
applied.

| Resource                            | Owner                    |
| ----------------------------------- | ------------------------ |
| State manager                       | Application              |
| Active and inactive state instances | State manager            |
| Queued state instances              | Transition queue         |
| State-specific resources            | Individual state         |
| Registered operation tables         | State operation registry |

Pointers returned by `currentState()` and `peekBelow()` are non-owning.

These pointers become invalid when the corresponding state is removed from the
stack.

Resources owned by inactive states remain allocated until explicitly released or
until the state is destroyed.

Applications should ensure that references held by states remain valid for the
lifetime of those states.

### Shutdown

The application invokes `onShutdown()` when its main loop exits normally.

Remaining states are cleared during engine cleanup, or before an active game
module is unloaded.

Applications that need to release states before destroying their own dependent
resources can explicitly clear the state stack at an appropriate shutdown point.

## Error Handling

The state manager validates queued transitions that require a new state
instance.

Queuing a `PUSH`, `REPLACE`, or `RESET` transition with a null state logs a
warning and rejects the request.

| Condition                                 | Behavior                               |
| ----------------------------------------- | -------------------------------------- |
| Pop an empty stack                        | No operation                           |
| Clear an empty stack                      | No operation on the state stack        |
| Request a state from an empty stack       | Returns null                           |
| Queue a transition requiring a null state | Logs a warning and rejects the request |
| Replace an empty stack with a valid state | Installs the supplied state            |

Immediate `pushState()` and `resetStates()` operations require a non-null state.

Application-specific validation, such as whether a transition is appropriate for
the current gameplay mode, remains the responsibility of the application.

State callbacks are not automatically protected by an exception recovery
mechanism.

Applications should handle recoverable failures according to their own
error-handling policies.

## Game-Module Hot Reload

Flint supports replacing compatible state behavior through game-module-provided
operation tables.

The state manager resolves behavior operations in the following order:

1. Game-module-provided operations.
2. Registered default state operations.
3. Normal C++ virtual dispatch.

This allows compatible state behavior to be updated without recreating existing
state instances.

Flint validates incoming operation tables against currently existing and queued
states before accepting a replacement.

Compatibility checks include state type identifiers, object size, alignment, and
required callback availability.

Matching size and alignment alone do not guarantee that two state layouts are
compatible.

State type identifiers are compiler-dependent and should not be used as
persistent save-file identifiers or as cross-toolchain identifiers.

See the \ref game-module-hot-reload "Game Module Hot Reload" guide for the
complete module integration workflow.

## Threading

State stack operations and lifecycle callbacks should be performed on the
application thread.

The state manager does not provide a general thread-safety guarantee.

Worker threads may perform independent simulation or loading tasks, but their
results should be synchronized before requesting state transitions or modifying
active states.

## Further Reading

- [Getting Started](getting-started.md)
- [Architecture and Lifecycle](architecture.md)
- [Input and Windows](input-and-window.md)
- [Rendering](rendering.md)
- [UI and FLML](ui-and-flml.md)
- \ref game-module-hot-reload "Game Module Hot Reload"
