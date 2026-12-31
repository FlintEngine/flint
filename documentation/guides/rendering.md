# Graphics and Rendering {#rendering}

Flint provides a 2D rendering system built on SDL3's GPU API.

The renderer manages GPU resources, shader pipelines, geometry batching, draw
ordering, and frame presentation. Applications describe rendering work through
drawables rather than issuing individual GPU commands directly.

## Graphics Backends

The graphics backend is configured through `FlintConfig`:

```cpp
config.engine.backend = Flint::GRAPHICS_BACKEND::AUTO;
```

| Backend | Shader format | Platform          |
| ------- | ------------- | ----------------- |
| Vulkan  | SPIR-V        | Windows and Linux |
| Metal   | MSL           | macOS             |

When using `AUTO`, Flint selects Vulkan on Windows and Linux and Metal on macOS.

A Direct3D 12 backend option is also exposed through the public configuration
API. However, Flint's built-in pipelines do not currently provide DXIL shader
binaries, so Direct3D 12 should not be considered a supported rendering backend.

The selected backend requires compatible graphics hardware and drivers.

## Renderer Architecture

`Flint::GPURenderer` manages the GPU device, swapchain, rendering pipelines, and
per-frame geometry storage.

Flint provides three built-in rendering pipelines:

| Pipeline           | Responsibility                                              |
| ------------------ | ----------------------------------------------------------- |
| Batch Pipeline     | Textured sprites, rectangles, circles, and batched geometry |
| Primitive Pipeline | Points, lines, and connected line strips                    |
| UI Pipeline        | User interface geometry and text                            |

The renderer also maintains shared vertex and index buffers, transfer buffers,
and a fallback white texture and sampler for untextured geometry.

Applications access the renderer through `Application::getRenderer()` or the
renderer reference provided to `State::render()`.

## Rendering a Frame

When using `Flint::Application`, the application manages the rendering lifecycle
automatically.

The active game state submits drawables through its `render()` callback.

The following diagram illustrates how submitted rendering work progresses
through the engine.

\dot digraph RenderingLifecycle { graph [ rankdir=TB, fontname="Helvetica",
nodesep=0.5, ranksep=0.5 ];

```
node [shape=box, style=rounded, fontname="Helvetica"];
edge [fontname="Helvetica", fontsize=10];

begin [label="GPURenderer::beginFrame()"];
acquired [label="Frame acquired?", shape=diamond];
skip [label="Skip rendering"];

state [label="State::render()"];
submit [label="GPURenderer::submit()"];
ui [label="Prepare UI"];

subgraph cluster_draw {
    label="GPURenderer::draw()";
    style=rounded;

    sort [label="Sort Drawables by Layer"];
    emit [label="Emit Geometry into RenderQueue"];
    overlay [label="Emit UI Overlay"];
    upload [label="Upload Frame Geometry\nand Deferred Resources"];
    execute [label="Execute Ordered Draw Runs"];

    sort -> emit -> overlay -> upload -> execute;
}

end [label="GPURenderer::endFrame()"];
present [label="Submit GPU Commands and Present"];

begin -> acquired;
acquired -> state [label="Yes"];
acquired -> skip [label="No"];

state -> submit -> ui -> sort;
execute -> end -> present;
```

} \enddot

Applications using `Flint::Application` should not manually call `beginFrame()`,
`draw()`, or `endFrame()` from a state.

The application skips rendering when the window is minimized or when a GPU frame
cannot be acquired.

### Manual Frame Execution

Applications managing the renderer directly must follow the frame execution
sequence:

```cpp
if (renderer.beginFrame()) {
  renderer.submit(drawable);

  renderer.draw();

  renderer.endFrame();
}
```

A successful call to `beginFrame()` acquires the GPU command buffer and
swapchain texture and prepares the initial render pass.

The renderer then collects and executes submitted rendering work before
`endFrame()` submits the GPU command buffer.

## Drawable Objects

`Flint::Drawable` is the base interface for objects that contribute rendering
work to a frame.

A drawable implements:

```cpp
virtual void emit(Flint::RenderQueue &queue) const = 0;
```

The renderer invokes `emit()` when constructing the render queue. Drawable
implementations describe geometry or enqueue custom rendering operations through
that queue.

Flint provides several built-in drawable types:

| Drawable                | Purpose                         |
| ----------------------- | ------------------------------- |
| `Flint::Sprite`         | Textured 2D geometry            |
| `Flint::RectangleShape` | Filled and outlined rectangles  |
| `Flint::CircleShape`    | Filled and outlined circles     |
| `Flint::PrimitiveArray` | Collections of points and lines |

### Submitting Drawables

The recommended submission interface uses shared ownership:

```cpp
renderer.submit(drawable, Flint::DrawLayer::Midground);
```

The renderer retains a shared reference to the drawable until the queued
rendering work has been processed.

Drawables must be submitted each frame in which they should appear. Submitting a
drawable does not permanently register it with the renderer.

The raw-pointer overload of `submit()` is deprecated because it does not
guarantee the lifetime of the submitted drawable.

### Draw Layers

Flint uses draw layers to control broad rendering order.

| Layer        | Intended use                             |
| ------------ | ---------------------------------------- |
| `Background` | Background imagery and terrain           |
| `Midground`  | Gameplay objects and characters          |
| `Foreground` | Foreground objects and effects           |
| `UI`         | Drawables rendered above gameplay layers |

Drawables are sorted from background to foreground while preserving submission
order within the same layer.

The retained UI system is emitted after the submitted drawables.

A drawable submitted to `DrawLayer::UI` still uses the world camera. The layer
controls ordering, not the coordinate system used for rendering.

## Rendering Shapes

Shapes provide a convenient way to render simple geometry without loading
external texture assets.

### Rectangles

```cpp
#include <flint/graphics/rectangle-shape.h>

auto rectangle = std::make_shared<Flint::RectangleShape>(
    Flint::Vec2f{64.f, 32.f},
    Flint::Color{213, 81, 40}
);

rectangle->setPosition({32.f, 24.f});
rectangle->setOutlineColor(Flint::Colors::white);
rectangle->setOutlineThickness(2.f);
```

Rectangles support:

- Position and dimensions.
- Fill and outline colors.
- Outline thickness.
- Independent horizontal and vertical scaling.
- Rotation and local origin.

Submit the rectangle during the state's rendering callback:

```cpp
renderer.submit(rectangle);
```

### Circles

```cpp
#include <flint/graphics/circle-shape.h>

auto circle = std::make_shared<Flint::CircleShape>(
    24.f,
    Flint::Colors::yellow
);

circle->setPosition({160.f, 90.f});
circle->setOutlineColor(Flint::Colors::white);
circle->setOutlineThickness(2.f);
```

A circle's origin is initialized to its center when constructed with a radius.

Circles are rendered using bounding quad geometry and the batch pipeline's
procedural circle rendering.

### Example Application State

The following state renders a rectangle and a circle within a fixed 320 by 180
logical camera view.

```cpp
#include <memory>

#include <flint/core/state.h>
#include <flint/camera/camera.h>
#include <flint/graphics/rectangle-shape.h>
#include <flint/graphics/circle-shape.h>

class ShapeState final : public Flint::State {
  public:
    ShapeState() {
      m_rectangle->setPosition({32.f, 24.f});
      m_circle->setPosition({160.f, 90.f});
    }

    void handleInput(Flint::IWindow &window) override {
      window.pollEvents([](const Flint::AppEvent &) {});
    }

    void update(float deltaTime) override {
      (void)deltaTime;
    }

    void render(Flint::GPURenderer &renderer,
                Flint::IWindow &window) override {
      (void)window;

      renderer.setCamera(m_camera);

      renderer.submit(m_rectangle,
                      Flint::DrawLayer::Midground);

      renderer.submit(m_circle,
                      Flint::DrawLayer::Foreground);
    }

  private:
    Flint::Camera m_camera{
        {320.f, 180.f},
        {320.f, 180.f}
    };

    std::shared_ptr<Flint::RectangleShape> m_rectangle =
        std::make_shared<Flint::RectangleShape>(
            Flint::Vec2f{64.f, 32.f},
            Flint::Color{213, 81, 40}
        );

    std::shared_ptr<Flint::CircleShape> m_circle =
        std::make_shared<Flint::CircleShape>(
            24.f,
            Flint::Colors::yellow
        );
};
```

Return an instance of `ShapeState` from the application's `createInitialState()`
implementation.

The drawable objects are created once and submitted again during each rendered
frame.

## Textures and Sprites

### Loading Textures

`Flint::AssetManager` provides cached GPU textures that can be shared by
multiple drawables.

The application exposes its asset manager through `getAssetManager()`.

```cpp
auto &texture =
    getAssetManager().getTexture("textures/player.png");
```

The asset manager loads and uploads the texture on first access. Subsequent
requests for the same asset path return the cached texture.

Asset paths are relative to the configured asset root.

For more information about loading and caching resources, see
[Assets](assets.md).

### Creating a Sprite

```cpp
#include <flint/graphics/sprite.h>

auto sprite = std::make_shared<Flint::Sprite>(&texture);

sprite->setPosition({100.f, 80.f});
sprite->setScale({2.f, 2.f});
```

A sprite initially uses the entire associated texture.

The available sprite transformations include:

| Method             | Purpose                                           |
| ------------------ | ------------------------------------------------- |
| `setPosition()`    | Set the world-space position of the sprite origin |
| `setOrigin()`      | Define the local position and rotation pivot      |
| `setScale()`       | Apply horizontal and vertical scaling             |
| `setRotation()`    | Set rotation in radians                           |
| `setColor()`       | Multiply the texture by an RGBA tint              |
| `move()`           | Translate the sprite by a world-space offset      |
| `setTextureRect()` | Select a region of the source texture             |

For example, a centered 32 by 32 sprite can be configured as:

```cpp
sprite->setTextureRect({0, 0, 32, 32});
sprite->setOrigin({16.f, 16.f});
sprite->setPosition({100.f, 80.f});
```

The sprite's position now represents its center rather than its top-left corner.

Negative scale values can be used to flip the texture horizontally or
vertically:

```cpp
sprite->setScale({-1.f, 1.f});
```

### Sprite Sheets

A sprite sheet contains multiple images or animation frames within a single
texture.

Select an individual frame using `setTextureRect()`:

```cpp
sprite->setTextureRect({
    32,
    0,
    32,
    32
});
```

The rectangle is expressed in source texture pixels.

Applications can implement sprite animation by changing the source rectangle as
animation time advances.

Using sprite sheets also allows multiple sprites to share the same GPU texture,
improving opportunities for batching.

### Texture Filtering

Textures loaded through `Flint::GPUTexture` currently use nearest-neighbor
filtering and clamp-to-edge addressing.

Nearest-neighbor filtering preserves sharp pixel boundaries when textures are
enlarged, making it suitable for pixel art.

Applications requiring alternative sampling behavior must manage the
corresponding GPU resources explicitly.

## Primitive Rendering

`Flint::PrimitiveArray` represents a collection of colored vertices in world
space.

Flint supports the following primitive topologies:

| Topology                   | Description                     |
| -------------------------- | ------------------------------- |
| `PrimitiveType::Points`    | Independent points              |
| `PrimitiveType::Lines`     | Independent pairs of vertices   |
| `PrimitiveType::LineStrip` | Connected sequences of vertices |

For example, a line segment can be created using:

```cpp
#include <flint/graphics/primitives.h>

auto line = std::make_shared<Flint::PrimitiveArray>(
    Flint::PrimitiveType::Lines
);

line->resize(2);

(*line)[0] = {
    {20.f, 20.f},
    Flint::Colors::white
};

(*line)[1] = {
    {100.f, 80.f},
    Flint::Colors::white
};
```

Submit the primitive array like any other drawable:

```cpp
renderer.submit(line, Flint::DrawLayer::Foreground);
```

Primitive arrays are useful for visualizing collision bounds, navigation paths,
spatial structures, and other debugging geometry.

## Coordinate Systems

Flint separates application-defined world coordinates from the physical
dimensions of the rendering surface.

| Coordinate space | Description                                           |
| ---------------- | ----------------------------------------------------- |
| Texture space    | Coordinates inside a source texture                   |
| Local space      | Coordinates relative to an object's origin            |
| World space      | Positions within the game world                       |
| Camera view      | The visible rectangle of the game world               |
| Screen space     | Coordinates relative to the rendering viewport        |
| UI space         | Interface coordinates independent of the world camera |

World-space geometry is projected through the active camera view onto the
rendering viewport.

The retained UI system uses its own screen-size-based projection rather than the
world camera.

## Camera

`Flint::Camera` describes a rectangular view of the game world.

```cpp
#include <flint/camera/camera.h>

Flint::Camera camera(
    {320.f, 180.f},
    {1280.f, 720.f}
);
```

The first argument defines the logical view size. The second defines the world
bounds.

Apply the camera during rendering:

```cpp
renderer.setCamera(camera);
```

The renderer copies the camera view when `setCamera()` is called. Changes made
to the camera afterward must be applied again before rendering.

### Camera Following

A camera can follow a world-space target:

```cpp
camera.update(0.15f);
camera.setTargetCenter(playerPosition);
```

`Camera::update()` configures the smoothing factor used by subsequent calls to
`setTargetCenter()`.

A smoothing value of `0` prevents movement, while `1` moves the camera
immediately to the target position, subject to its world bounds.

Values between `0` and `1` interpolate toward the target.

Camera smoothing is currently applied per call rather than being automatically
adjusted using delta time.

### Camera Zoom

```cpp
camera.setZoom(2.f);
```

Increasing the zoom reduces the visible world-space area while maintaining the
logical view dimensions.

| Zoom  | Effect                                     |
| ----- | ------------------------------------------ |
| `0.5` | Show a larger portion of the world         |
| `1.0` | Use the original logical view size         |
| `2.0` | Show half the world-space width and height |

The renderer also rounds the camera's world-space origin relative to its zoom
factor to improve pixel alignment.

### Camera Bounds

World bounds can be updated independently of the view size:

```cpp
camera.setWorldSize({2048.f, 2048.f});
camera.setViewSize({320.f, 180.f});
```

Camera following attempts to constrain the visible area within the configured
world bounds.

Applications should account for cases where the visible camera area is larger
than the available world.

### Camera and Viewport Responsibilities

The camera determines which part of the world is visible.

The viewport determines where that view is rendered on the physical GPU
rendering surface.

These are independent concepts.

For example, a 320 by 180 camera view rendered into a 1280 by 720 viewport is
displayed at four times its original logical dimensions.

Flint does not automatically preserve the camera's aspect ratio when projecting
onto a differently proportioned viewport. Applications requiring letterboxing,
integer scaling, or a fixed aspect ratio must configure their viewport
accordingly.

### Configuring the Viewport

The renderer supports explicitly setting a GPU viewport:

```cpp
SDL_GPUViewport viewport{};

viewport.x = 0.f;
viewport.y = 0.f;
viewport.w = 1280.f;
viewport.h = 720.f;
viewport.min_depth = 0.f;
viewport.max_depth = 1.f;

renderer.setViewport(viewport);
```

Without an explicit viewport, Flint uses the swapchain's dimensions.

The application's global resize handler updates the viewport to match the
resized window. Applications using a custom viewport must account for this
behavior.

The current renderer uses a single world camera projection during draw
execution. Changing the camera between individual `submit()` calls does not
associate separate camera views with those drawables.

### Screen-to-World Conversion

The camera provides a method for converting logical screen coordinates into
world coordinates:

```cpp
const Flint::Vec2f worldPosition =
    camera.screenToWorld(screenPosition, screenSize);
```

The supplied position must already be expressed in the camera's logical screen
coordinates.

The method does not automatically compensate for viewport offsets, letterboxing,
or differences between logical and physical resolutions.

Applications requiring exact alignment with the rendered view should also
account for the camera origin rounding performed by the renderer.

See [Input and Windows](input-and-window.md) for mouse coordinate conversion and
display scaling.

## Render Queue and Batching

`Flint::RenderQueue` is the intermediary between drawable objects and GPU
execution.

Each submitted drawable contributes geometry or custom rendering operations
through its `emit()` implementation.

The queue supports:

| Method          | Purpose                                        |
| --------------- | ---------------------------------------------- |
| `quad()`        | Emit a textured quad                           |
| `solidQuad()`   | Emit an untextured colored quad                |
| `circle()`      | Emit a filled circle or ring                   |
| `lines()`       | Emit point or line geometry                    |
| `deferUpload()` | Schedule GPU resource uploads before rendering |
| `custom()`      | Schedule custom GPU rendering operations       |

The queue is transient and belongs to the current frame-construction phase.

Do not retain references to a render queue after `emit()` returns.

### Geometry Batching

Flint combines consecutive geometry submissions that use the same GPU texture
and sampler into a shared indexed draw run.

It also combines compatible consecutive point and independent-line submissions.

Separate line strips are not combined because doing so would introduce unwanted
connecting segments.

Batching preserves rendering order rather than globally rearranging geometry by
texture.

For example:

```text
Submission order:

Sprite A  -> Texture 1
Sprite B  -> Texture 1
Sprite C  -> Texture 2
Sprite D  -> Texture 1

Resulting draw runs:

Run 1     -> Sprite A and Sprite B
Run 2     -> Sprite C
Run 3     -> Sprite D
```

Although sprites A, B, and D share the same texture, sprite D cannot be combined
with the first run without changing the rendering order.

### Frame Buffer Management

The renderer collects geometry and indices in CPU-side frame storage.

Before executing draw runs, the accumulated geometry is uploaded to shared GPU
buffers through transfer buffers.

These buffers are reused across frames and expanded when additional capacity is
required.

This reduces repeated GPU allocations and allows multiple drawables to share
geometry uploads.

### Creating Custom Drawables

Applications can implement their own drawable types by deriving from
`Flint::Drawable`.

```cpp
#include <flint/graphics/drawable.h>
#include <flint/graphics/render-queue.h>

class Highlight final : public Flint::Drawable {
  public:
    void emit(Flint::RenderQueue &queue) const override {
      queue.solidQuad(
          {{32.f, 32.f}, {64.f, 16.f}},
          {255, 255, 0, 128}
      );
    }
};
```

Submit the custom drawable using the standard renderer interface:

```cpp
auto highlight = std::make_shared<Highlight>();

renderer.submit(highlight, Flint::DrawLayer::Foreground);
```

Implementations should contribute geometry through the render queue rather than
issuing immediate SDL GPU commands.

### Custom GPU Operations

For rendering operations that cannot be expressed through the built-in geometry
methods, the render queue provides two callback interfaces.

`deferUpload()` schedules resource transfers before the rendering pass executes.

`custom()` schedules operations within the ordered rendering stream and provides
access to the active GPU command buffer and render pass.

Custom draw operations interrupt adjacent batch runs.

These interfaces allow application-specific shaders and pipelines to participate
in the renderer's frame execution.

The command buffer and render pass supplied to callbacks are valid only within
their execution scope and must not be retained.

The renderer's direct `getCommandBuffer()` and `getRenderPass()` accessors are
deprecated for drawable emission. Use the render queue callback interfaces
instead.

## UI Rendering

Flint integrates retained UI rendering into the main application rendering
pipeline.

After the active game state submits its drawables, the application prepares the
active UI context.

`Flint::UICanvas` collects UI geometry and text, schedules its GPU uploads, and
emits a custom rendering operation after the world drawables.

This allows the interface to be rendered using its own screen-space projection
independently of the world camera.

Applications using `Flint::Application` do not need to manually execute the
retained UI rendering pipeline.

## Frame Presentation and Pacing

### Clear Color

The renderer clears the swapchain texture at the beginning of each successfully
acquired frame.

Configure the clear color through:

```cpp
getRenderer().setClearColor({213, 81, 40});
```

This can be performed during the application's `onInit()` callback.

### Presentation Mode

The presentation mode determines how GPU frames are presented to the display.

Configure it before constructing the application:

```cpp
config.engine.presentMode =
    Flint::GRAPHICS_PRESENT_MODE::VSYNC;
```

Flint exposes three presentation modes:

| Mode        | Behavior                                                         |
| ----------- | ---------------------------------------------------------------- |
| `VSYNC`     | Synchronizes presentation with display refresh                   |
| `IMMEDIATE` | Presents frames without synchronization to refresh               |
| `MAILBOX`   | Allows newer frames to replace queued frames before presentation |

Presentation mode availability depends on the GPU backend and the underlying
display system.

Flint falls back to VSYNC when the requested presentation mode is unsupported.

### Frame Rate Limit

The application provides an optional software frame rate limit:

```cpp
config.engine.maxFPS = 60.f;
```

Values less than or equal to zero disable this limit.

The frame rate limit is independent of the GPU presentation mode. Disabling the
software limit does not disable VSYNC.

For more information about application timing and frame execution, see
[Architecture and Lifecycle](architecture.md).

## Performance and Diagnostics

### Rendering Performance

To improve rendering performance:

- Reuse drawable objects instead of recreating them every frame.
- Share textures between related sprites.
- Use sprite sheets where practical.
- Avoid unnecessary texture loading and GPU resource creation.
- Minimize custom rendering callbacks when standard batching is sufficient.
- Avoid submitting unnecessary off-screen geometry.

Flint's renderer processes submitted drawables but does not provide general
automatic scene visibility management.

Applications are responsible for determining which game objects should be
submitted.

### Debug Builds

Debug builds enable SDL GPU debug mode and Flint's GPU resource tracking
infrastructure.

GPU resource tracking records creation and release information for tracked
resources, including:

- GPU buffers.
- GPU textures.
- GPU samplers.
- GPU shaders.

The tracking interface includes `GPU_REPORT_LEAKS()` for reporting tracked
resources that have not been released.

Reports should be generated after the relevant GPU resources have been cleaned
up.

The resource tracker is not a complete GPU memory profiler. It only accounts for
resources registered with its tracking mechanisms.

Additional validation and diagnostic output depend on the selected graphics
backend, installed drivers, and available validation tools.

### Rendering Statistics

The current public renderer interface does not expose a dedicated per-frame
statistics object for draw calls, triangle counts, or GPU timing.

Applications requiring detailed performance measurements should use appropriate
profiling and GPU inspection tools.

## GPU Resource Lifetime

GPU resources are associated with the device through which they were created.

Resources must not outlive that device.

| Resource                                  | Owner                                |
| ----------------------------------------- | ------------------------------------ |
| GPU device                                | GPURenderer                          |
| Built-in rendering pipelines              | GPURenderer                          |
| Frame vertex, index, and transfer buffers | GPURenderer                          |
| Default white texture and sampler         | GPURenderer                          |
| Cached GPU textures                       | AssetManager                         |
| Texture and sampler handles               | GPUTexture instance                  |
| Submitted drawable references             | GPURenderer until draw execution     |
| UI rendering buffers and font caches      | UICanvas                             |
| Swapchain textures                        | SDL GPU swapchain                    |
| Active command buffers and render passes  | Renderer and SDL GPU frame execution |
| Application-created GPU resources         | Consuming application                |

### Drawable and Texture Ownership

A sprite stores a non-owning pointer to its associated `GPUTexture`.

```cpp
auto &texture = assets.getTexture("textures/player.png");

auto sprite = std::make_shared<Flint::Sprite>(&texture);
```

The shared pointer owns the sprite, not the texture.

The referenced texture must remain valid while the sprite can be submitted and
while GPU commands that use the texture are being processed.

Do not cache raw SDL texture or sampler handles across asset hot reloads. The
asset manager can replace the underlying GPU resources when an asset changes.

### Application-Owned Resources

Applications that create custom shaders, GPU buffers, textures, samplers,
pipelines, or render targets are responsible for releasing those resources
appropriately.

Use `Application::onShutdown()` or the relevant state lifecycle callbacks to
release application-owned resources before the renderer and its GPU device are
destroyed.

When using low-level SDL GPU resources, follow SDL's resource-release and
synchronization requirements.

Do not manually release GPU resources owned by Flint or destroy the underlying
renderer-owned GPU device.

All rendering submissions and GPU resource operations should normally occur on
the application thread.

## Further Reading

- [Architecture and Lifecycle](architecture.md)
- [Assets](assets.md)
- [Input and Windows](input-and-window.md)
- [State Management](state-management.md)
