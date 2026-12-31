# Input and Windows {#input-window}

Flint provides an SDL3-backed window interface, event dispatch, and keyboard and
gamepad state queries. Applications use these interfaces to handle gameplay
input, window behavior, and interaction with the retained UI system.

## Window Lifecycle

`Flint::IWindow` abstracts platform window operations. `Flint::SdlWindow`
implements this interface using SDL3.

When using `Flint::Application`, the engine creates and owns the window.
Applications do not need to create or destroy it manually.

### Window Configuration

Set the initial window properties before constructing the application:

```cpp
Flint::FlintConfig config;

config.app.windowTitle = "Hello, Flint!";
config.app.width = 1280;
config.app.height = 720;
config.app.resizable = true;
config.app.fullscreen = false;
```

Flint creates the window hidden and requests high pixel density. The window
becomes visible when `Application::run()` starts, after application
initialization and initial state creation.

Window creation failures are reported through exceptions.

### Accessing the Window

The application exposes its window through `getWindow()`. The active state also
receives a window reference in `handleInput()` and `render()`.

| Method               | Purpose                                        |
| -------------------- | ---------------------------------------------- |
| `getSize()`          | Get the current window size in physical pixels |
| `setTitle()`         | Change the window title                        |
| `isOpen()`           | Check whether the window is marked as open     |
| `close()`            | Request the application window to close        |
| `hasFocus()`         | Check whether the window has input focus       |
| `isFullscreen()`     | Query the current fullscreen state             |
| `setFullscreen()`    | Enter or leave fullscreen mode                 |
| `getMousePosition()` | Get the mouse position in window-space pixels  |
| `getNativeHandle()`  | Access the underlying SDL window handle        |

The returned window reference does not transfer ownership. Do not destroy the
window or retain its handle after engine shutdown.

Calling `IWindow::close()` marks the window as closed without immediately
destroying it. The application loop exits when it next checks the window's open
state. The native window is destroyed when the application releases its runtime
systems.

### Fullscreen

Applications can change fullscreen mode at runtime:

```cpp
window.setFullscreen(!window.isFullscreen());
```

> Flint currently also toggles fullscreen automatically when F11 is released.
> This is handled globally before the active state's event callback and is not
> currently configurable.

## Event Handling

Flint translates SDL events into `Flint::AppEvent` instances. Each event
contains an `EventType` discriminator and, where applicable, a payload
containing event-specific data.

### Polling Events

The active state is responsible for polling window events during its input
callback:

```cpp
void handleInput(Flint::IWindow &window) override {
  window.pollEvents([](const Flint::AppEvent &event) {
    if (event.type == Flint::EventType::KeyDown &&
        event.key.keycode == SDLK_SPACE) {
      // Handle a spacebar press.
    }
  });
}
```

Even states that do not require gameplay input must call `pollEvents()` so that
Flint can process window, controller, and UI events. An empty event callback is
sufficient when no application-specific event handling is needed.

Event polling should normally occur once per frame on the application thread.

### Event Dispatch

For each pending SDL event, Flint performs the following operations:

1. Translate the SDL event into an `AppEvent`.
2. Invoke registered global event listeners in registration order.
3. Invoke the callback supplied to `pollEvents()`.

The application registers a global listener that handles window behavior,
controller lifecycle, display scaling, and UI event routing.

Applications can register additional global listeners using
`IWindow::addGlobalEventListener()`.

Listeners are retained by the window; the current interface does not provide a
removal function. Captured objects must remain valid while the listener can be
invoked.

The callback does not consume or cancel an event. Global handlers, including UI
event routing, execute before the state's callback.

### Supported Events

| Category           | Event types                                       | Payload                                      |
| ------------------ | ------------------------------------------------- | -------------------------------------------- |
| Application        | `Quit`                                            | None                                         |
| Keyboard           | `KeyDown`, `KeyUp`                                | `key.keycode`                                |
| Mouse movement     | `MouseMove`                                       | `mouseMove.position`                         |
| Mouse buttons      | `MouseButtonDown`, `MouseButtonUp`                | `mouseButton.button`, `mouseButton.position` |
| Gamepad axes       | `GamepadAxisMove`                                 | `gamepadAxis.axis`, `gamepadAxis.value`      |
| Gamepad buttons    | `GamepadButtonPressed`, `GamepadButtonReleased`   | `gamepadButton.button`                       |
| Gamepad connection | `GamepadConnected`, `GamepadDisconnected`         | None                                         |
| Window             | `WindowResized`, `WindowMoved`, `WindowMinimized` | None                                         |
| Window focus       | `WindowFocusGained`, `WindowFocusLost`            | None                                         |
| Display            | `WindowDisplayScaleChanged`                       | None                                         |
| Other              | `Unknown`                                         | None                                         |

Check the event type before accessing its corresponding union member.

Events without a payload require querying the appropriate subsystem for
additional information. For example, call `window.getSize()` after a resize
event.

The current event abstraction does not expose every SDL event or field. Mouse
wheel input, text input, key-repeat metadata, and per-controller identifiers are
not exposed through `AppEvent`.

### Focus and Minimization

Flint performs the following global actions in response to window events:

| Event                       | Engine behavior                                                                       |
| --------------------------- | ------------------------------------------------------------------------------------- |
| `Quit`                      | Marks the window as closed                                                            |
| `WindowFocusLost`           | Closes the active gamepad and resets SDL keyboard state                               |
| `WindowFocusGained`         | Detects a gamepad, requests keyboard state restoration, and clears the minimized flag |
| `WindowMinimized`           | Marks the window as minimized, suspending rendering                                   |
| `WindowResized`             | Updates the renderer viewport and the active UI root, if present                      |
| `WindowDisplayScaleChanged` | Updates the UI display scale                                                          |

Application and state updates continue while rendering is suspended.
Applications that need to pause gameplay when the window loses focus should
implement that policy themselves.

Use `window.hasFocus()` to determine whether gameplay input should be accepted.

## Keyboard and Gamepad State

`Flint::InputManager` is a namespace providing access to global input state. It
is not an application-owned object.

Include its public interface when querying input state:

```cpp
#include <flint/input/input.h>
```

### Events and State Queries

Flint provides two complementary approaches to input:

- Events report individual input changes.
- State queries report which controls are currently held and the current values
  of analogue controls.

Use events for discrete interactions and state queries for continuous actions
such as movement.

Calling an input-state query does not replace `IWindow::pollEvents()`.

### Keyboard

Use SDL keycode constants such as `SDLK_W`, `SDLK_A`, `SDLK_S`, and `SDLK_D` to
identify keyboard input.

```cpp
void handleInput(Flint::IWindow &window) override {
  window.pollEvents([](const Flint::AppEvent &) {});

  if (!window.hasFocus()) {
    return;
  }

  const auto keys = Flint::InputManager::pollKeyboardState();

  if (keys.contains(SDLK_W)) {
    // Move up while W is held.
  }
}
```

The keyboard-state query converts SDL scancodes to keycodes using the current
modifier state. Applications requiring physical-key bindings independent of
keyboard layout need to account for this distinction.

### Input Snapshots

`Flint::InputManager::pollCurrentState()` collects keyboard and active gamepad
state in a single `Flint::InputSnapshot`.

| Member         | Contents                                             |
| -------------- | ---------------------------------------------------- |
| `keysDown`     | Set of currently held SDL keycodes                   |
| `buttonsDown`  | Set of currently held gamepad buttons                |
| `leftStick`    | Left analogue stick position, from -1 to 1 per axis  |
| `rightStick`   | Right analogue stick position, from -1 to 1 per axis |
| `rightTrigger` | Right trigger value, from 0 to 1                     |

Without an open gamepad, the gamepad fields remain empty or zero.

Applications can retain the previous snapshot and compare it with the current
snapshot to distinguish a newly pressed control from one that remains held.

For example, given two successive snapshots:

```cpp
const bool jumpPressed =
    current.keysDown.contains(SDLK_SPACE) &&
    !previous.keysDown.contains(SDLK_SPACE);
```

The application is responsible for maintaining the previous snapshot. Flint does
not automatically track per-action transitions or provide a gameplay
action-binding system.

### Restoring Input After Focus Changes

When focus returns, the global window handler requests a keyboard state
restoration. Applications retaining previous input snapshots can use the request
to refresh their baseline without treating already-held keys as newly pressed
controls.

```cpp
const auto current = Flint::InputManager::pollCurrentState();

if (Flint::InputManager::consumeKeyboardRestoreRequest()) {
  // Reset the application's previous input snapshot.
}
```

The request is shared globally and is cleared when consumed. It should normally
be managed by the application's central input-handling code.

## Mouse Input

Mouse movement and button events contain positions in window-space physical
pixels.

```cpp
#include <SDL3/SDL_mouse.h>

// Inside the event callback:
if (event.type == Flint::EventType::MouseButtonDown &&
    event.mouseButton.button == SDL_BUTTON_LEFT) {
  const Flint::Vec2f position = event.mouseButton.position;

  // Handle a click at position.
}
```

For continuous cursor tracking, query the current position instead:

```cpp
const Flint::Vec2f mousePosition = window.getMousePosition();
```

The event position describes the position associated with that event, whereas
`getMousePosition()` queries the current cursor position.

Both are already converted to physical pixels. Do not apply window pixel-density
scaling a second time.

## Gamepad Input

Gamepad support is enabled by default. It can be configured before application
construction:

```cpp
config.engine.enableGamepads = true;
config.engine.enableHaptics = true;
```

Flint's built-in gamepad state queries use one active SDL gamepad. The
application detects a controller during initialization when gamepad support is
enabled, and the global event handler handles controller connection,
disconnection, and focus changes.

### Buttons and Axes

Gamepad buttons use SDL's position-based naming convention rather than
device-specific button labels.

| Button                 | Typical Xbox label | Typical PlayStation label |
| ---------------------- | ------------------ | ------------------------- |
| `GamepadButton::south` | A                  | Cross                     |
| `GamepadButton::east`  | B                  | Circle                    |
| `GamepadButton::west`  | X                  | Square                    |
| `GamepadButton::north` | Y                  | Triangle                  |

Use the position-based enum values when defining gameplay actions.

```cpp
const auto input = Flint::InputManager::pollCurrentState();

if (input.buttonsDown.contains(Flint::GamepadButton::south)) {
  // Handle the bottom face button.
}

Flint::Vec2f movement = input.leftStick;
```

Gamepad axis events expose individual stick and trigger values. The input
snapshot exposes both sticks and the right trigger; the left trigger is
available through axis events rather than the snapshot.

Flint normalizes analogue stick values to the range -1 to 1. Applications should
apply their own gameplay dead zones to avoid unintended movement caused by small
stick deviations.

### Active Input Source

Applications can distinguish keyboard and mouse activity from gamepad activity,
for example to select appropriate input prompts:

```cpp
Flint::InputManager::updateInputSource(window);

if (Flint::InputManager::isControllerActive) {
  // Display controller prompts.
} else {
  // Display keyboard and mouse prompts.
}
```

Call `updateInputSource()` after polling events, typically once per frame. The
main application loop does not call it automatically.

`isControllerActive` indicates the selected input source, not whether a gamepad
is physically connected.

### Vibration

Use `InputManager::rumble()` to request vibration on the active gamepad:

```cpp
Flint::InputManager::rumble(0.5f, 0.25f, 150);
```

The first two arguments represent low- and high-frequency motor strengths, in
the range 0 to 1. The final argument is the duration in milliseconds.

Rumble depends on the device's hardware support and is a no-op when no gamepad
is open.

## UI Input

`Flint::Application` forwards polled events to the active UI context through
`Flint::UISystem`.

The current UI event mapping includes:

| Action   | Keyboard           | Gamepad             |
| -------- | ------------------ | ------------------- |
| Navigate | Arrow keys or WASD | D-pad or left stick |
| Submit   | Enter or Space     | South face button   |
| Cancel   | Escape             | East face button    |

Mouse input is also routed to the active UI context.

UI routing is independent of gameplay input. Because global listeners run before
the state's callback and do not consume events, applications should decide when
gameplay input is appropriate, such as disabling player movement while a menu is
active.

## Coordinate Systems and Display Scaling

Flint uses several coordinate spaces when processing input and rendering.
Understanding the differences is important on high-density displays and when
using a camera.

| Coordinate space    | Description                                                                        |
| ------------------- | ---------------------------------------------------------------------------------- |
| Window coordinates  | SDL window-relative coordinates before pixel-density conversion                    |
| Window-space pixels | Physical pixels relative to the window's top-left corner                           |
| UI layout           | Interface dimensions measured and arranged using the screen size and display scale |
| World coordinates   | Application-defined positions in the game world                                    |

### High-Density Displays

Flint requests a high-pixel-density SDL window. The window dimensions used at
creation may differ from the physical pixel dimensions returned by `getSize()`.

`SdlWindow` multiplies SDL mouse coordinates by the window's pixel density
before exposing them through mouse events and `getMousePosition()`.

`mapPixelToCoords()` currently performs the same pixel-density conversion on a
supplied position. Despite its name, it does not apply a camera transformation.

Pass unscaled SDL window coordinates to this function. Do not use it on
already-converted Flint mouse positions.

Flint separately obtains SDL's display scale and passes it to the UI system.
Pixel density and display scale serve different purposes and should not be
treated as interchangeable.

### Window Resizing

When a window resize event occurs, Flint updates the renderer viewport to match
the current physical window dimensions.

The current implementation also sets the active UI root size, clamping its width
to the range 300 to 1000 pixels. This is a current implementation limitation
rather than a general requirement for UI layout.

During rendering, UI layout also receives the current screen size and display
scale.

Applications that maintain their own camera or game-specific viewport should
update those settings when the window is resized.

### Screen-to-World Conversion

Mouse coordinates are relative to the window, not the game world. Use
`Flint::Camera::screenToWorld()` when interpreting a pointer position relative
to a camera.

For a camera whose logical view matches the full window pixel size:

```cpp
const auto size = window.getSize();
const auto mousePosition = window.getMousePosition();

const Flint::Vec2f worldPosition =
    camera.screenToWorld(mousePosition, size);
```

The camera conversion divides the screen-space position by the camera zoom and
adds the camera view's world-space origin.

If the game uses a smaller viewport, a fixed logical resolution, or
letterboxing, first subtract the viewport origin and convert the mouse position
into the camera's logical screen coordinates.

The current implementation of `screenToWorld()` does not use its screen-size
argument to perform viewport or resolution scaling.

For more information about camera configuration and rendering coordinates, see
[Rendering](rendering.md).

## Platform Integration and Limitations

Applications can access the engine's underlying SDL window when
platform-specific integration is required:

```cpp
#include <SDL3/SDL.h>

auto *sdlWindow =
    static_cast<SDL_Window *>(window.getNativeHandle());
```

The handle remains owned by Flint. Do not destroy it or independently manage its
event queue, as doing so may interfere with the engine's event processing.

The current input and window interfaces have the following limitations:

- Built-in gamepad state queries are limited to one active gamepad.
- The `AppEvent` abstraction exposes a subset of SDL events.
- Gameplay action mappings and input remapping are application responsibilities.
- `setMouseCursor()` is currently unimplemented in `SdlWindow`.

Keep window operations and input polling on the application thread. Device
availability and support for features such as fullscreen and vibration depend on
the platform and hardware.

## Further Reading

- [Architecture and Lifecycle](architecture.md)
- [State Management](state-management.md)
- [Rendering](rendering.md)
