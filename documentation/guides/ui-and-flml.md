# UI and FLML {#ui-and-flml}

## Overview

Flint provides a retained-mode user interface system for creating menus,
heads-up displays, settings screens, and other game interfaces.

Interfaces can be constructed directly in C++ or defined declaratively using
Flint Markup Language (FLML), an XML-based markup language.

Both approaches produce the same underlying UI node hierarchy and integrate with
Flint's rendering, input, and resource systems.

## UI Architecture

The UI system is composed of several cooperating components.

```text
Flint::Application
├── UISystem
│   ├── UIContext: main-menu
│   │   └── UINode tree
│   ├── UIContext: settings
│   │   └── UINode tree
│   └── UIContext: hud
│       └── UINode tree
└── UICanvas
```

| Component   | Responsibility                                                  |
| ----------- | --------------------------------------------------------------- |
| `UISystem`  | Manages named UI contexts and routes events                     |
| `UIContext` | Owns a UI tree and manages layout, focus, and navigation        |
| `UINode`    | Base class for UI elements and their properties                 |
| `UICanvas`  | Generates UI geometry, renders text, and manages font resources |
| `UIParser`  | Parses FLML documents into structured layout data               |
| `UIBuilder` | Constructs UI nodes from parsed layout data                     |

### Retained-Mode UI

Unlike an immediate-mode interface, Flint retains its UI hierarchy between
frames.

Each node stores its properties, children, layout information, visibility, and
interaction state.

Applications modify existing nodes rather than reconstructing the entire
interface during every rendering callback.

The active UI context is automatically rendered as part of the application's
rendering lifecycle.

Applications using `Flint::Application` do not need to render the active UI
context manually.

## UI Contexts

A `Flint::UIContext` represents an independent user interface.

Contexts can be used to separate interfaces such as:

- Main menus.
- Settings screens.
- Pause menus.
- Heads-up displays.
- Inventory screens.

The `UISystem` manages these contexts using unique names.

### Managing Contexts

The application-owned UI system is accessible through:

```cpp
auto &ui = getUISystem();
```

Create a context:

```cpp
auto *context = ui.createContext("main-menu");
```

Activate an existing context:

```cpp
ui.setActiveContext("main-menu");
```

Retrieve a context:

```cpp
auto *context = ui.getContext("main-menu");
```

Deactivate the current context without destroying it:

```cpp
ui.clearActiveContext();
```

Destroy a context and its UI hierarchy:

```cpp
ui.destroyContext("main-menu");
```

Only one context is active at a time. The active context receives UI events and
contributes its rendering work to the current frame.

Switching contexts does not destroy the previously active interface.

## UI Nodes and Widgets

All UI elements derive from `Flint::UINode`.

Flint currently provides the following built-in widgets.

| Widget | C++ Class         | Description                             |
| ------ | ----------------- | --------------------------------------- |
| Panel  | `Flint::UIPanel`  | Container for organizing child elements |
| Label  | `Flint::UILabel`  | Displays text                           |
| Button | `Flint::UIButton` | Interactive text or icon button         |
| Slider | `Flint::UISlider` | Adjustable numeric value                |
| Sprite | `Flint::UISprite` | Displays a texture                      |

Panels organize their children but do not draw a background by default.

Buttons support text, an optional sprite icon, and visual feedback when hovered
or focused.

### Creating an Interface Programmatically

UI trees can be constructed directly in C++ without using FLML.

```cpp
#include <flint/ui/widgets/panel.h>
#include <flint/ui/widgets/label.h>
#include <flint/ui/widgets/button.h>

#include <memory>
#include <utility>
```

The following example can be placed inside an application's `onInit()`
implementation:

```cpp
auto &ui = getUISystem();

auto *context = ui.createContext("main-menu");

auto panel = std::make_unique<Flint::UIPanel>();
panel->setLayout(Flint::UILayoutDirection::Vertical);
panel->setPadding({24, 24, 24, 24});
panel->setGap(12);

auto title = std::make_unique<Flint::UILabel>("Main Menu");
title->setFontSize(32);

auto button = std::make_unique<Flint::UIButton>("Continue");
button->setID("continue-button");

button->setOnClick([this]() {
  getUISystem().clearActiveContext();
});

panel->addChild(std::move(title));
panel->addChild(std::move(button));

context->setRoot(std::move(panel));

ui.setActiveContext("main-menu");
```

Ownership of child nodes is transferred to their parent through
`std::unique_ptr`.

Ownership of the root node is transferred to the UI context.

## Flint Markup Language (FLML)

FLML is an XML-based declarative language for describing Flint user interfaces.

FLML documents use the `.flml` file extension and describe UI elements, layout
properties, text, and visual appearance.

Application behavior remains implemented in C++.

FLML does not require a browser, HTML runtime, JavaScript, or CSS engine.

### Document Structure

Each FLML document contains a single named `context` root element.

```xml
<context name="main-menu">
  <panel layout="vertical" gap="12">
    <label>Main Menu</label>
    <button id="start-button">Start</button>
  </panel>
</context>
```

The context name identifies the interface within the `UISystem`.

The root context creates a structural panel. Layout and appearance properties
should be applied to its child elements rather than the `context` element
itself.

Use lowercase element names and unique node IDs within each context.

### Supported Elements

| Element    | Purpose                                               |
| ---------- | ----------------------------------------------------- |
| `context`  | Defines a named UI context                            |
| `panel`    | Groups and arranges child elements                    |
| `label`    | Displays text                                         |
| `button`   | Defines an interactive button                         |
| `slider`   | Defines an adjustable numeric value                   |
| `sprite`   | Displays an image                                     |
| `property` | Provides an alternative syntax for element properties |

### Properties

Properties are normally specified as XML attributes.

```xml
<label font-size="24" color="white">
  Hello, Flint!
</label>
```

FLML also supports nested `property` elements:

```xml
<label>
  <property name="font-size" value="24" />
  <property name="color" value="white" />
  Hello, Flint!
</label>
```

Both examples describe the same label properties.

### Text and Comments

Text content is placed between an element's opening and closing tags.

```xml
<label>Settings</label>
```

Standard XML character entities can be used where necessary:

```xml
<label>Graphics &amp; Audio</label>
```

FLML also supports XML comments:

```xml
<!-- Main menu title -->
<label font-size="32">Main Menu</label>
```

## Layout Example

Create the following file inside the application's asset directory:

```text
assets/
└── ui/
    └── settings.flml
```

`settings.flml`:

```xml
<context name="settings">
  <panel layout="vertical"
         layout-grow="1"
         horizontal-align="stretch"
         padding="24"
         gap="12">

    <label id="title"
           font-size="28"
           color="white">
      Settings
    </label>

    <label font-size="18" color="white">
      Volume
    </label>

    <slider id="volume"
            min="0"
            max="1"
            step="0.05"
            value="0.5"
            width="240"
            height="24"
            trackbar-color="#464646"
            fill-color="#D55128"
            thumb-color="white"
            hover-color="#FFD080" />

    <button id="close-button"
            font-size="18"
            color="white"
            hover-color="#FFD080">
      Close
    </button>

  </panel>
</context>
```

This interface defines a vertical settings panel containing a title, a volume
label, a slider, and a button.

The slider stores a numeric value between zero and one. Application code
determines how that value is used.

## Loading FLML Content

`Flint::Application::loadUIContent()` loads an FLML document through the
configured asset loader.

```cpp
const auto name = loadUIContent("ui/settings.flml");

if (!name.empty()) {
  getUISystem().setActiveContext(name);
}
```

The loading process consists of:

1. Reading the FLML document through the asset loader.
2. Parsing the XML document.
3. Creating or retrieving the named UI context.
4. Constructing the UI node hierarchy.
5. Loading any required sprite textures.
6. Assigning the constructed hierarchy to the context.

The function returns the context name when a context is loaded.

Loading a context does not automatically activate it.

Asset paths are resolved through the configured asset loader. Do not include the
asset root itself in the supplied path.

See [Asset Management](assets.md).

## Connecting Application Behavior

FLML describes the interface but does not define application logic.

Interactive widgets are accessed through their IDs and connected to C++
callbacks.

### Finding Nodes

`UIContext::findById()` searches the context's node hierarchy for an element
with the specified ID.

```cpp
auto *context = getUISystem().getContext("settings");

if (context) {
  auto *node = context->findById("volume");
}
```

The returned pointer is non-owning.

Use `dynamic_cast` when accessing widget-specific functionality.

### Binding Events

The following example loads the settings interface and connects its interactive
widgets inside `onInit()`.

```cpp
#include <flint/ui/widgets/button.h>
#include <flint/ui/widgets/slider.h>

#include <stdexcept>
```

```cpp
void onInit() override {
  const auto name = loadUIContent("ui/settings.flml");

  if (name.empty()) {
    throw std::runtime_error("Failed to load settings interface");
  }

  auto &ui = getUISystem();
  auto *context = ui.getContext(name);

  if (!context) {
    throw std::runtime_error("Settings context not found");
  }

  auto *slider = dynamic_cast<Flint::UISlider *>(
      context->findById("volume")
  );

  auto *button = dynamic_cast<Flint::UIButton *>(
      context->findById("close-button")
  );

  if (!slider || !button) {
    throw std::runtime_error("Required UI widgets not found");
  }

  slider->onChange([](float value) {
    FLINT_APP_INFO("Volume: {}", value);
  });

  button->setOnClick([this]() {
    getUISystem().clearActiveContext();
  });

  ui.setActiveContext(name);
}
```

The slider callback is invoked when its value changes.

The button callback deactivates the interface without destroying it.

Applications can use these callbacks to update settings, request state
transitions, or activate other UI contexts.

### Modifying Existing Elements

UI properties can be modified after a node has been created.

```cpp
auto *context = getUISystem().getContext("settings");

if (context) {
  auto *title = context->findById("title");

  if (title) {
    title->setText("Audio Settings");
    title->setColor({255, 255, 255, 255});
  }
}
```

Changes affecting visibility, text dimensions, or layout properties may require
a new layout calculation.

The current layout implementation recalculates geometry on initial rendering and
when the screen size or display scale changes. Arbitrary node mutations do not
automatically invalidate the layout.

## Styling

FLML supports individual styling properties on UI elements.

It does not currently provide CSS stylesheets, selectors, style inheritance, or
a cascading style system.

### Common Properties

| Property           | Description                                   |
| ------------------ | --------------------------------------------- |
| `id`               | Identifier used to locate a node              |
| `visible`          | Controls whether an element is displayed      |
| `disabled`         | Disables interaction with an element          |
| `width`            | Requested element width                       |
| `height`           | Requested element height                      |
| `x`                | Local horizontal position offset              |
| `y`                | Local vertical position offset                |
| `color`            | Text color or sprite tint                     |
| `hover-color`      | Interaction color for supported widgets       |
| `horizontal-align` | Horizontal layout alignment                   |
| `vertical-align`   | Vertical layout alignment                     |
| `layout-grow`      | Relative allocation of available layout space |

Property behavior depends on the widget type. For example, labels primarily
derive their dimensions from measured text, while sprites and sliders can use
explicit dimensions.

### Colors

FLML supports named, hexadecimal, RGB, and RGBA color values.

```xml
<label color="white">Named Color</label>

<label color="#D55128">Hexadecimal Color</label>

<label color="rgb(213, 81, 40)">RGB Color</label>

<label color="rgba(213, 81, 40, 0.5)">RGBA Color</label>
```

Supported hexadecimal formats are:

| Format      | Description                    |
| ----------- | ------------------------------ |
| `#RGB`      | Short RGB hexadecimal notation |
| `#RRGGBB`   | RGB hexadecimal notation       |
| `#RRGGBBAA` | RGB with alpha transparency    |

RGB components range from 0 to 255.

The alpha component of `rgba()` ranges from 0.0 to 1.0.

Supported named colors include `white`, `black`, `red`, `green`, `blue`,
`yellow`, `cyan`, `magenta`, and `transparent`.

### Typography

Text appearance can be configured using the following properties.

| Property       | Description                                  |
| -------------- | -------------------------------------------- |
| `font-family`  | Registered font family name                  |
| `font-size`    | Font size before display scaling             |
| `font-weight`  | Requested font weight                        |
| `optical-bias` | Vertical optical adjustment of rendered text |

```xml
<label font-family="default"
       font-size="32"
       font-weight="400"
       color="white">
  Hello, Flint!
</label>
```

Flint can initialize an embedded default font through its engine configuration.

Applications can also register custom TrueType font resources using
`UICanvas::loadFont()` and select them by their registered family name.

Font weights select registered font variants. They do not automatically generate
bold or other font styles.

Custom fonts should be registered before the interface is rendered for the first
time.

## Layout

Flint uses a two-stage layout process.

1. **Measure:** determines the desired dimensions of UI elements.
2. **Arrange:** assigns their final positions and dimensions.

Containers recursively measure and arrange their children.

### Layout Direction

The `panel` element supports three layout directions.

| Direction    | Behavior                                              |
| ------------ | ----------------------------------------------------- |
| `vertical`   | Arranges children from top to bottom                  |
| `horizontal` | Arranges children from left to right                  |
| `none`       | Positions children independently within the container |

Vertical layout is the default.

```xml
<panel layout="horizontal" gap="16">
  <button>Previous</button>
  <button>Next</button>
</panel>
```

Panels can be nested to construct more complex interfaces.

### Padding and Spacing

The `padding` property defines the space between a panel's boundaries and its
children.

The `gap` property defines the spacing between sequential children.

```xml
<panel layout="vertical" padding="24" gap="12">
  <label>Settings</label>
  <button>Graphics</button>
  <button>Audio</button>
</panel>
```

Padding supports one to four numeric values.

| Example      | Interpretation           |
| ------------ | ------------------------ |
| `24`         | All sides                |
| `12 24`      | Vertical, horizontal     |
| `12 24 8`    | Top, horizontal, bottom  |
| `12 24 8 16` | Top, right, bottom, left |

### Alignment

The `horizontal-align` and `vertical-align` properties control how an element is
positioned within the space allocated by its parent container.

Supported alignment values are:

| Value     | Behavior                                          |
| --------- | ------------------------------------------------- |
| `start`   | Align toward the beginning                        |
| `center`  | Center within the available space                 |
| `end`     | Align toward the end                              |
| `stretch` | Expand across the available space where supported |

The aliases `left` and `right` are also accepted for `start` and `end`,
respectively.

```xml
<panel layout="vertical"
       layout-grow="1"
       horizontal-align="stretch">
  <label horizontal-align="center" font-size="32">
    Main Menu
  </label>
</panel>
```

Alignment controls the layout of the element itself rather than providing a
general-purpose text alignment system.

### Layout Growth

The `layout-grow` property allows children to share available space along a
panel's primary layout axis.

```xml
<panel layout="horizontal"
       horizontal-align="stretch"
       gap="12">

  <panel layout-grow="1">
    <label>Left</label>
  </panel>

  <panel layout-grow="2">
    <label>Right</label>
  </panel>

</panel>
```

The second panel receives twice the allocated remaining space of the first
panel.

Layout growth is a lightweight proportional sizing mechanism. It is not a
complete implementation of CSS Flexbox.

### Independent Positioning

Panels using `layout="none"` arrange their children independently.

```xml
<panel layout="none"
       layout-grow="1"
       horizontal-align="stretch">

  <label x="24" y="24">
    Score: 0
  </label>

  <label horizontal-align="center"
         vertical-align="center">
    Ready
  </label>

</panel>
```

This layout is useful for overlays and interfaces that do not require sequential
child positioning.

### Display Scaling

Flint integrates display scaling into UI layout and rendering.

Text, sprites, and supported widget metrics use the configured display scale,
while the final layout rectangles operate within the UI canvas coordinate space.

Not all layout properties are scaled uniformly by every widget.

Applications should test interfaces at different window dimensions and display
scaling settings.

See [Input and Windows](input-and-window.md).

## Widget-Specific Properties

### Buttons

Buttons display text, an optional sprite icon, or both.

```xml
<button id="play-button"
        font-size="24"
        color="white"
        hover-color="#D55128">
  Play
</button>
```

Buttons activate their registered callback when clicked with the left mouse
button or submitted through keyboard or gamepad navigation.

Mouse activation currently occurs on button press.

An optional sprite icon can be included:

```xml
<button id="settings-button"
        icon-placement="left"
        gap="8"
        color="white">

  <sprite src="textures/settings.png"
          width="24"
          height="24" />

  Settings

</button>
```

| Property         | Description                                          |
| ---------------- | ---------------------------------------------------- |
| `icon-placement` | Places the icon to the `left` or `right` of the text |
| `gap`            | Spacing between the icon and text                    |

### Sliders

Sliders expose a numeric value within a configurable range.

```xml
<slider id="volume"
        min="0"
        max="100"
        step="5"
        value="50"
        width="240"
        track-height="6"
        thumb-width="16"
        thumb-height="20"
        trackbar-color="#404040"
        fill-color="#D55128"
        thumb-color="white"
        hover-color="yellow" />
```

| Property         | Description                     |
| ---------------- | ------------------------------- |
| `min`            | Minimum value                   |
| `max`            | Maximum value                   |
| `step`           | Value increment                 |
| `value`          | Initial value                   |
| `track-height`   | Height of the slider track      |
| `thumb-width`    | Width of the slider handle      |
| `thumb-height`   | Height of the slider handle     |
| `trackbar-color` | Color of the unfilled track     |
| `fill-color`     | Color of the filled track       |
| `thumb-color`    | Default handle color            |
| `hover-color`    | Handle color during interaction |

A step value of zero allows continuous pointer-based adjustment.

Slider values are constrained to their configured range.

### Sprites

Sprites display textures within the UI hierarchy.

```xml
<sprite src="textures/logo.png"
        width="128"
        height="128"
        horizontal-align="center" />
```

The `src` property identifies an image accessible through the application's
asset loader.

Paths are relative to the configured asset root, not the directory containing
the FLML document.

Textures loaded by the FLML builder are retained by their associated UI context.

## Input and Navigation

Flint integrates UI event processing with its normal window event system.

Events are translated into `UIEvent` instances and routed to the active UI
context.

Applications must continue polling window events inside the active game state's
`handleInput()` implementation.

### Input Methods

The UI system supports mouse, keyboard, and gamepad interaction.

| Action         | Keyboard        | Gamepad                  |
| -------------- | --------------- | ------------------------ |
| Navigate up    | Up arrow / W    | D-pad up / Left stick    |
| Navigate down  | Down arrow / S  | D-pad down / Left stick  |
| Navigate left  | Left arrow / A  | D-pad left / Left stick  |
| Navigate right | Right arrow / D | D-pad right / Left stick |
| Submit         | Enter / Space   | South face button        |
| Cancel         | Escape          | East face button         |

Mouse input supports pointer movement and button interaction.

Gamepad interaction requires the corresponding engine subsystem to be enabled.

### Focus Management

The active context tracks its currently focused UI node.

Keyboard and gamepad navigation traverse visible, enabled, focusable elements in
tree order.

Navigation wraps when reaching the beginning or end of the available focusable
elements.

When a slider is focused, left and right navigation adjust its value rather than
moving focus to another element.

Applications can assign focus explicitly:

```cpp
auto *context = getUISystem().getActiveContext();

if (context) {
  auto *button = context->findById("close-button");

  if (button) {
    context->setFocusedNode(button);
  }
}
```

The supplied node must belong to the context and should be visible, enabled, and
focusable.

Focus can be cleared using `UIContext::clearFocus()`.

The cancel action clears focus but does not automatically close the interface or
change application state.

### Accessibility Considerations

Built-in keyboard and gamepad navigation allow interfaces to be operated without
a mouse.

When designing interfaces:

- Provide descriptive text for interactive elements.
- Use sufficiently large text and interaction areas.
- Maintain adequate foreground and background contrast.
- Provide distinguishable hover and focus states.
- Avoid relying exclusively on color to communicate information.
- Test navigation using keyboard and gamepad input.

Flint does not currently expose a native accessibility tree or screen reader
integration.

## Rendering Integration

The UI system renders through `Flint::UICanvas`, which uses the application's
GPU renderer.

```text
Active UI Context
        |
        v
UI Node Hierarchy
        |
        v
UI Canvas
        |
        v
Render Queue
        |
        v
GPU Renderer
```

The canvas generates rendering work for UI geometry, textures, and text.

Flint integrates this work into the application's normal rendering lifecycle.

UI coordinates are independent of the game world's camera transform.

See [Rendering](rendering.md).

## Validation and Error Handling

FLML documents must contain valid XML syntax and a supported root context.

Malformed XML and missing asset files are reported through Flint's logging
system.

An empty context name returned by `loadUIContent()` indicates that the
application should not continue activating that context.

The runtime parser and builder are not strict schema validators. Unsupported
elements may be skipped, and unsupported properties may be ignored.

Applications should verify that required widgets exist and have the expected
types before registering callbacks.

The FLML developer tooling provides additional validation while editing
interface documents.

## Resource Ownership and Lifetime

UI contexts own their root nodes, and each node owns its child elements.

Pointers returned by `getContext()`, `getRoot()`, and `findById()` do not
transfer ownership.

These pointers become invalid when their corresponding context or node hierarchy
is destroyed.

Applications should observe the following requirements:

- Do not retain pointers to destroyed UI nodes.
- Rebind callbacks after replacing a UI hierarchy.
- Ensure externally owned textures outlive widgets using them.
- Defer destructive UI hierarchy changes until event dispatch has completed.
- Destroy contexts containing GPU resources before the application's GPU device
  is released.

Applications can release their UI contexts during `onShutdown()`:

```cpp
void onShutdown() override {
  getUISystem().destroyContext("settings");
  getUISystem().destroyContext("main-menu");
}
```

FLML documents and their context-owned textures do not currently participate
automatically in the asset manager's hot reload system.

## Developer Tooling

Flint provides dedicated language tooling for FLML through the
[Flint UI Language Tools](https://github.com/FlintEngine/ui-language-tools)
project.

The language tooling is maintained separately from the engine and communicates
using the Language Server Protocol (LSP).

### Features

The current tooling provides:

- FLML syntax highlighting.
- Context-aware element and property completion.
- Hover documentation.
- Markup and property diagnostics.
- Color previews and color editing.

Editor-specific features may vary depending on the integration.

### Visual Studio Code

Install the
[Flint UI Language Server](https://marketplace.visualstudio.com/items?itemName=FlintEngine.flint-ui-language-server)
extension from the Visual Studio Marketplace.

The extension recognizes `.flml` documents automatically.

It also supports FLML syntax highlighting inside Markdown code blocks identified
with the `flml` language identifier.

### JetBrains IDEs

The
[Flint UI Language Server](https://plugins.jetbrains.com/plugin/35227-flint-ui-language-server)
plugin provides FLML language support for compatible JetBrains IDEs, including
CLion.

Consult the plugin's compatibility information for supported IDE versions.

### Standalone Language Server

The language server is also available as an npm package for editors supporting
the Language Server Protocol.

Node.js 20 or newer is required.

```sh
npm install -g @flintengine/language-server
```

The server can be launched using:

```sh
flint-language-server
```

Configure the editor's LSP client to launch this command for `.flml` files using
standard input and output.

## Current Limitations

Flint's UI system is intended primarily for lightweight game interfaces.

The current implementation does not provide:

- CSS stylesheets or cascading style rules.
- Automatic text wrapping and scroll containers.
- Built-in text input fields and complex selection widgets.
- Automatic layout invalidation for all runtime property changes.
- Automatic FLML hot reload.
- Native accessibility platform integration.

Applications can extend the UI system through custom C++ node implementations
and application-specific behavior.

## Further Reading

- [Getting Started](getting-started.md)
- [Architecture and Lifecycle](architecture.md)
- [Input and Windows](input-and-window.md)
- [Rendering](rendering.md)
- [Asset Management](assets.md)
