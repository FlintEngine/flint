# Assets and Packaging {#assets}

Flint separates asset storage and retrieval from runtime resource creation and
caching.

Applications can load assets from the filesystem or provide their own
asset-loading implementation without changing the engine's rendering, audio, or
user interface systems.

## Asset Architecture

Flint provides three primary components for asset management:

| Component             | Responsibility                                        |
| --------------------- | ----------------------------------------------------- |
| `Flint::IAssetLoader` | Abstract interface for accessing raw asset data       |
| `Flint::FileSystem`   | Disk-backed implementation of the asset loader        |
| `Flint::AssetManager` | GPU texture caching and asset hot-reload coordination |

The following diagram illustrates how applications access assets through Flint.

\dot digraph AssetArchitecture { graph [ rankdir=TB, fontname="Helvetica",
nodesep=0.5, ranksep=0.6 ];

```
node [shape=box, style=rounded, fontname="Helvetica"];
edge [fontname="Helvetica", fontsize=10];

application [label="Application"];

manager [label="AssetManager"];
loader [label="IAssetLoader"];
textures [label="Cached GPU Textures"];

filesystem [label="FileSystem"];
custom [label="Custom Asset Loader"];

storage [label="Asset Directory", shape=folder];
archive [label="Archive or Custom Storage", shape=folder];

application -> manager [label="Texture Requests"];
application -> loader [label="Raw Asset Requests"];

manager -> loader [label="Read / Query Revision"];
manager -> textures [label="Create / Cache"];

loader -> filesystem;
loader -> custom;

filesystem -> storage;
custom -> archive;
```

} \enddot

The asset loader provides raw bytes. Individual engine subsystems interpret
those bytes and create the appropriate runtime resources.

## Asset Directory

By default, `Flint::Application` creates a filesystem-backed asset loader using
the configured asset root.

```cpp
Flint::FlintConfig config;

config.app.assetRoot = "assets";
```

A typical asset directory may contain:

```text
assets/
├── textures/
│   ├── player.png
│   └── environment.png
├── audio/
│   ├── click.wav
│   └── ambience.ogg
├── fonts/
│   └── regular.ttf
├── ui/
│   └── main-menu.flml
├── shaders/
└── data/
    └── settings.json
```

This directory structure is an application convention rather than a requirement
imposed by Flint.

### Asset Paths

Asset paths are relative to the configured asset root.

For example, the following file:

```text
assets/textures/player.png
```

Is accessed using:

```cpp
getAssetLoader().getAsset("textures/player.png");
```

Do not include the asset root itself when referencing individual assets.

Use consistent path names and forward slashes when referencing assets across
platforms.

### Working Directory

A relative filesystem asset root is resolved relative to the application's
process working directory, not necessarily the directory containing the
executable.

For example:

```cpp
config.app.assetRoot = "assets";
```

Requires the `assets` directory to be accessible from the application's working
directory.

Applications can also configure an absolute asset root when appropriate.

### Path Restrictions

`Flint::FileSystem` rejects:

- Absolute asset paths.
- Paths containing a filesystem root name or root directory.
- Paths that resolve outside the configured asset root.
- Symbolic links that resolve outside the configured asset root.

These restrictions apply to asset paths supplied to the loader, not to the asset
root itself.

Applications implementing their own asset loaders are responsible for defining
and enforcing their corresponding path restrictions.

## Loading Raw Assets

The `Flint::IAssetLoader` interface provides direct access to asset contents.

Its public methods are:

| Method               | Purpose                                                    |
| -------------------- | ---------------------------------------------------------- |
| `getAsset()`         | Return the complete contents of an asset                   |
| `hasAsset()`         | Check whether an asset is available                        |
| `getAssetRevision()` | Query an asset's revision token                            |
| `isDoneLoading()`    | Query whether the loader has finished preparing its assets |

### Accessing the Asset Loader

The application exposes its configured asset loader through `getAssetLoader()`.

```cpp
auto &loader = getAssetLoader();

std::vector<char> data =
    loader.getAsset("data/settings.json");
```

The returned vector contains the raw asset bytes.

Flint does not automatically parse application-specific file formats.
Applications are responsible for interpreting their own configuration files,
level data, and other custom resources.

For example, a text asset can be converted to a string:

```cpp
const auto data =
    getAssetLoader().getAsset("data/settings.json");

const std::string text(data.begin(), data.end());
```

### Checking Asset Availability

```cpp
auto &loader = getAssetLoader();

if (loader.hasAsset("textures/player.png")) {
  const auto data = loader.getAsset("textures/player.png");

  // Process the asset.
}
```

For the filesystem loader, `hasAsset()` checks whether the resolved path refers
to an existing regular file.

This does not guarantee that the file can subsequently be read or successfully
decoded.

Applications should still handle loading failures.

### Using FileSystem Directly

The filesystem loader can also be used independently:

```cpp
#include <flint/resource/filesystem.h>

Flint::FileSystem filesystem("assets");

const auto data =
    filesystem.getAsset("data/settings.json");
```

`Flint::FileSystem` performs synchronous file loading and returns the entire
contents of each requested file.

It does not maintain a raw-byte cache.

For synchronous filesystem loading, `isDoneLoading()` always returns `true`.

## Resource Formats

Flint's asset loader is independent of file format.

The supported resource formats depend on the subsystem consuming the returned
asset data.

| Resource                  | Processing subsystem         |
| ------------------------- | ---------------------------- |
| Images and textures       | SDL3_image                   |
| Audio                     | SDL3_mixer                   |
| Fonts                     | SDL3_ttf                     |
| UI documents              | Flint Markup Language (FLML) |
| GPU shaders               | SDL3 GPU API                 |
| Application-specific data | Consuming application        |

Image, audio, and font format availability depends on the corresponding SDL
libraries and their build configurations.

PNG images, WAV audio, and TrueType fonts are suitable starting formats when
developing a Flint application.

Flint's built-in rendering shaders and default font are embedded into the engine
during its build. Applications do not need to provide copies of those resources
in their asset directories.

## Texture Management

`Flint::AssetManager` provides GPU texture creation, caching, and automatic
texture hot reload.

The application creates an asset manager using its configured asset loader and
renderer-owned GPU device.

### Loading a Texture

Access the asset manager through `getAssetManager()`:

```cpp
auto &assets = getAssetManager();

auto &texture =
    assets.getTexture("textures/player.png");
```

On the first request for a texture, the asset manager:

1. Queries the asset's revision.
2. Retrieves the raw image bytes.
3. Decodes the image using SDL3_image.
4. Creates and uploads a GPU texture.
5. Stores the texture in the cache.

Subsequent requests using the same asset path return the cached `GPUTexture`
instance.

### Using Cached Textures

Cached textures can be shared between multiple sprites.

```cpp
#include <memory>
#include <flint/graphics/sprite.h>

auto &texture =
    assets.getTexture("textures/player.png");

auto firstSprite =
    std::make_shared<Flint::Sprite>(&texture);

auto secondSprite =
    std::make_shared<Flint::Sprite>(&texture);
```

Both sprites use the same cached GPU texture.

A sprite stores a non-owning pointer to its texture and does not control the
texture's lifetime.

For more information about drawing and transforming sprites, see
[Rendering](rendering.md).

### Cache Keys

Textures are cached using the asset path string as the key.

Repeated requests using the same key reuse the existing texture rather than
uploading another copy.

Different path strings can produce separate cache entries even if the asset
loader resolves them to the same file.

Use consistent asset paths throughout the application to avoid unnecessary
duplicate GPU resources.

### Cache Lifetime

Cached textures remain owned by the asset manager until it is destroyed.

The current public asset manager interface does not provide individual texture
eviction or automatic cache-size limits.

Applications loading large numbers of distinct textures should account for their
GPU memory requirements.

Do not manually release the underlying GPU texture or sampler owned by an asset
manager entry.

## Loading Other Resources

The asset manager currently caches GPU textures.

Other resource types are loaded through the asset loader and passed to their
corresponding engine subsystems.

### Fonts

Applications can register font data with `Flint::UICanvas`:

```cpp
const bool loaded = getUICanvas().loadFont(
    getAssetLoader().getAsset("fonts/regular.ttf"),
    "application-font",
    400
);

if (loaded) {
  getUICanvas().setDefaultFont("application-font");
}
```

The font is registered using a name and weight.

Flint retains the font data and creates font instances as needed for rendering
text.

Registering font data does not immediately open every possible font size.
Additional loading failures may be reported when the font is first used.

### UI Documents

FLML documents can be loaded through the application:

```cpp
const std::string contextName =
    loadUIContent("ui/main-menu.flml");

if (!contextName.empty()) {
  getUISystem().setActiveContext(contextName);
}
```

`loadUIContent()` parses the document and creates its UI contexts using the
configured asset loader.

The returned string identifies the first context declared in the document.

An empty result indicates that no context was successfully returned.
Asset-loading or resource-creation exceptions may also propagate to the caller.

### Audio

Audio resources can be obtained as raw asset data and passed to `Flint::Audio`.

```cpp
auto audioData =
    getAssetLoader().getAsset("audio/click.wav");

const int soundId = getAudioEngine().loadSound(
    audioData.data(),
    audioData.size()
);
```

A return value of `-1` indicates that loading failed.

Applications should retain the source audio byte storage for the lifetime of the
loaded sound when using memory-backed audio streams.

Audio resources are managed by the audio subsystem rather than cached by
`AssetManager`.

### Shaders

The renderer provides helpers for loading backend-specific shader assets.

```cpp
const auto shaderData =
    getRenderer().loadShader("shaders/custom.vert");
```

The renderer appends the extension associated with its active shader format.

For a Vulkan application, the example resolves to:

```text
shaders/custom.vert.spv
```

Applications using custom shaders must provide shader binaries compatible with
the selected graphics backend.

## Asset Hot Reload

Flint supports asset hot reload through revision tracking and periodic polling.

Asset hot reload is enabled by default in Debug builds and disabled by default
in Release builds.

It can be configured explicitly:

```cpp
config.engine.enableAssetHotReload = true;
```

Asset hot reload operates independently of game-module code hot reload.

### Revision Tracking

Every asset loader implements:

```cpp
uint64_t getAssetRevision(const std::string &path) const;
```

A revision is an opaque value used to identify whether an asset has changed.

The revision contract is:

- A nonzero value identifies an available asset.
- Zero indicates an unavailable asset.
- A changed revision indicates that the asset should be considered for
  reloading.
- An unchanged revision indicates that no change has been detected.

Revision values should only be compared for equality.

They must not be interpreted as chronological timestamps, ordered version
numbers, or increasing counters.

For example:

```cpp
const uint64_t currentRevision =
    loader.getAssetRevision("data/settings.json");

if (currentRevision != 0 &&
    currentRevision != previousRevision) {
  // The asset has changed.
}
```

The filesystem loader derives its revision from the file's last modification
time.

This allows Flint to detect changes without reading the entire file during each
revision query.

Changes that preserve the same modification timestamp may not be detected.

### Automatic Texture Reload

When hot reload is enabled, the asset manager periodically checks the revisions
of its cached textures.

When a texture changes, Flint attempts to read the new asset and upload a
replacement GPU texture.

The cached `GPUTexture` wrapper is reassigned in place, preserving the cache
entry while replacing its underlying GPU resources.

The following diagram illustrates the cached texture reload process.

\dot digraph TextureHotReload { graph [ rankdir=TB, fontname="Helvetica",
nodesep=0.5, ranksep=0.5 ];

```
node [shape=box, style=rounded, fontname="Helvetica"];
edge [fontname="Helvetica", fontsize=10];

poll [label="AssetManager::update()"];
revision [label="Query Asset Revision"];

available [label="Asset available?", shape=diamond];
changed [label="Revision changed?", shape=diamond];

load [label="Read and Upload Replacement"];
success [label="Reload successful?", shape=diamond];

replace [label="Replace Cached GPU Resources"];
keep [label="Keep Existing Texture"];

poll -> revision -> available;

available -> changed [label="Yes"];
available -> keep [label="No"];

changed -> load [label="Yes"];
changed -> keep [label="No"];

load -> success;

success -> replace [label="Yes"];
success -> keep [label="No"];
```

} \enddot

Existing drawables that reference the cached texture can continue using the same
texture wrapper.

However, applications must not retain raw SDL GPU texture or sampler handles
across reloads.

If an updated texture changes dimensions, sprite source rectangles and
application-specific layout information may also need to be updated.

### Missing or Invalid Assets

If a cached texture is removed from storage, Flint retains its last successfully
loaded contents.

If a replacement cannot be read, decoded, or uploaded, the previous texture
remains available.

A failed replacement is retried when the loader reports another revision change.

This allows applications to continue rendering while assets are being edited.

### Reload Frequency

The asset manager checks asset revisions at intervals of approximately 250
milliseconds.

When using `Flint::Application`, the application loop calls
`AssetManager::update()` automatically.

Applications managing an asset manager independently must call `update()`
regularly.

Hot reload is polling-based rather than an operating system filesystem
notification mechanism.

## Asset Change Watches

Automatic resource replacement currently applies to cached GPU textures.

Applications can monitor other assets through `AssetManager::watch()`.

A watch registers a callback that is invoked when the loader reports a stable
revision change.

This is useful for:

- Configuration files.
- Level and map data.
- UI documents.
- Custom shader assets.
- Application-specific resource formats.

### Registering a Watch

```cpp
auto watch = assets.watch(
    "data/settings.json",
    [](const std::string &path) {
      FLINT_APP_INFO("Asset changed: {}", path);

      // Reload application-specific data.
    }
);
```

The returned `AssetManager::WatchHandle` controls the lifetime of the
registration.

The callback remains registered only while its watch handle remains active.

### Retaining Watch Handles

A watch handle should normally be stored as a member of the object responsible
for the watched resource.

For example:

```cpp
class SettingsResource {
  public:
    explicit SettingsResource(Flint::AssetManager &assets)
      : m_assets(assets) {
      reload();

      m_watch = m_assets.watch(
          "data/settings.json",
          [this](const std::string &) {
            reload();
          }
      );
    }

    void reload() {
      m_data = m_assets.getLoader().getAsset(
          "data/settings.json"
      );

      // Parse and apply the updated settings.
    }

  private:
    Flint::AssetManager &m_assets;
    std::vector<char> m_data;

    Flint::AssetManager::WatchHandle m_watch;
};
```

The asset manager must outlive objects that access it.

Destroying the watch handle automatically removes its registration before the
owning object's destruction completes.

Watch handles are move-only and cannot be copied.

### Cancelling a Watch

A registered watch can be cancelled explicitly:

```cpp
watch.reset();
```

Its active state can be queried using:

```cpp
if (watch.isActive()) {
  // The watch is still registered.
}
```

Watch handles also become inactive when their asset manager is destroyed.

### Watch Behavior

Asset change callbacks are processed during `AssetManager::update()` on the
application thread.

The asset manager waits for a detected revision to remain stable before invoking
the callback.

The current implementation uses:

| Setting                               | Duration |
| ------------------------------------- | -------- |
| Asset revision polling interval       | 250 ms   |
| Watch revision stabilization interval | 150 ms   |

The actual callback delay depends on polling frequency and application
execution.

If a watched file disappears, Flint logs the missing asset and waits for it to
return.

A watch callback is not automatically invoked merely because an asset has
disappeared.

If a callback throws an exception, Flint catches and logs the exception. That
revision is considered delivered, and the callback will not be retried until a
new revision change is detected.

Watch callbacks can register additional watches or cancel existing watches.

### Enabling and Disabling Hot Reload

Hot reload can also be controlled at runtime:

```cpp
assets.setHotReloadEnabled(false);
```

Re-enable it using:

```cpp
assets.setHotReloadEnabled(true);
```

The current state can be queried through:

```cpp
assets.isHotReloadEnabled();
```

Disabling hot reload suspends automatic texture reloads and watch callbacks
without removing existing registrations.

## Custom Asset Loaders

Applications can implement `Flint::IAssetLoader` to provide asset storage
appropriate to their distribution requirements.

Possible implementations include:

- Archive-backed asset loaders.
- Memory-backed asset collections.
- Embedded application resources.
- Virtual filesystems.
- Application-specific resource stores.

Flint does not require a particular archive or package format.

### Implementing IAssetLoader

A custom asset loader must implement all four interface methods.

The following example provides an immutable collection of in-memory assets.

```cpp
#include <flint/core/asset-loader.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class MemoryAssetLoader final : public Flint::IAssetLoader {
  public:
    using AssetMap =
        std::unordered_map<std::string, std::vector<char>>;

    explicit MemoryAssetLoader(AssetMap assets)
      : m_assets(std::move(assets)) {
    }

    std::vector<char> getAsset(
        const std::string &path) override {
      const auto it = m_assets.find(path);

      if (it == m_assets.end()) {
        throw std::runtime_error(
            "Asset not found: " + path
        );
      }

      return it->second;
    }

    bool hasAsset(
        const std::string &path) const override {
      return m_assets.contains(path);
    }

    uint64_t getAssetRevision(
        const std::string &path) const override {
      return hasAsset(path) ? 1 : 0;
    }

    bool isDoneLoading() const override {
      return true;
    }

  private:
    AssetMap m_assets;
};
```

This implementation returns a stable nonzero revision for every available asset
because its contents cannot change.

A custom loader supporting mutable assets should return a new revision whenever
an asset's contents change.

Do not return zero for available assets simply because hot reload is
unsupported.

### Integrating a Custom Loader

Provide the loader through the application constructor:

```cpp
HelloApplication(
    const Flint::FlintConfig &config,
    Flint::IAssetLoader &assetLoader
)
  : Application(config, assetLoader) {
}
```

The consuming application can then construct its asset loader before creating
the Flint application:

```cpp
MemoryAssetLoader::AssetMap assetData;

// Populate assetData with application resources.

MemoryAssetLoader loader(std::move(assetData));

HelloApplication app(config, loader);

app.run();
```

The provided loader must remain valid for the entire lifetime of the
application.

When a custom loader is supplied, Flint uses that loader instead of creating its
default `FileSystem` instance.

The custom loader is responsible for interpreting asset paths and defining its
storage location.

### Asynchronous Asset Loaders

The `isDoneLoading()` interface allows custom loaders to report whether their
resources are ready.

However, the main application lifecycle does not automatically wait for an
asynchronous loader to finish.

Applications using asynchronous asset loading must manage readiness and
synchronization before Flint or application systems attempt to retrieve the
required assets.

## Packaging Assets

Flint's asset-loader abstraction allows applications to choose how their
resources are distributed.

Two common approaches are:

- Distributing assets as individual files.
- Packaging assets into an application-defined archive.

The engine does not currently provide a built-in archive format, archive
creation utility, or automatic application asset packaging system.

### Distributing Loose Assets

A simple application distribution may contain:

```text
application/
├── HelloFlint.exe
├── assets/
│   ├── textures/
│   ├── audio/
│   ├── fonts/
│   └── ui/
└── required runtime libraries
```

The executable name and runtime library layout depend on the target platform and
build configuration.

Configure the application to use the packaged asset directory:

```cpp
config.app.assetRoot = "assets";
```

The application must be launched with a working directory from which the asset
root can be resolved.

### Copying Assets with CMake

Applications can copy their asset directory alongside the executable after
building:

```cmake
add_custom_command(
        TARGET HelloFlint
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:HelloFlint>/assets"
        VERBATIM
)
```

This copies the application assets into the executable's output directory when
the target is built.

A post-build command does not necessarily execute when only an asset file
changes. Applications requiring automatic asset synchronization should configure
an appropriate asset-copy target or development staging process.

### Installing Assets with CMake

Applications can also include their assets during installation:

```cmake
install(
        TARGETS HelloFlint
        RUNTIME DESTINATION bin
)

install(
        DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/"
        DESTINATION bin/assets
)
```

A resulting installation may resemble:

```text
install/
└── bin/
    ├── HelloFlint.exe
    └── assets/
        ├── textures/
        ├── audio/
        └── ui/
```

Runtime library distribution must be handled separately according to the target
platform and SDK configuration.

### Archive-Based Distribution

Applications requiring a single asset package can implement an archive-backed
`IAssetLoader`.

The archive loader should:

1. Locate and open the archive.
2. Build or read an index of available asset paths.
3. Retrieve the requested asset bytes.
4. Validate asset offsets, lengths, and other metadata.
5. Provide the required asset availability and revision queries.

For mutable archives, the loader must detect changes and update its revision
information appropriately.

The archive format, compression, integrity validation, and package generation
process are responsibilities of the consuming application.

## Ownership and Resource Lifetimes

Asset storage and runtime resource ownership are separate responsibilities.

| Resource                  | Owner                     |
| ------------------------- | ------------------------- |
| Default filesystem loader | Application               |
| Custom asset loader       | Consuming application     |
| Raw asset byte vectors    | Caller receiving the data |
| Cached GPU textures       | AssetManager              |
| Font data and font caches | UICanvas                  |
| Loaded audio resources    | Audio                     |
| Watch registration        | Associated WatchHandle    |

The asset manager borrows both its asset loader and GPU device.

These objects must remain valid for the lifetime of the asset manager.

References to cached resources must not be used after their owning subsystem has
been destroyed.

## Threading

`Flint::FileSystem` and `Flint::AssetManager` do not provide internal
synchronization for concurrent access.

Applications should perform the following operations on the application thread:

- Accessing and modifying the GPU texture cache.
- Registering and cancelling asset watches.
- Executing asset-manager updates.
- Creating or replacing engine-owned GPU resources.
- Applying asset reload results to runtime systems.

Applications may implement background file reading, decompression, and other
independent CPU-side asset processing.

Custom loaders and worker systems must provide their own synchronization where
concurrent access is required.

Resource creation and integration must also respect the threading requirements
of the consuming engine subsystem.

## Error Handling

Asset-loading failures can occur during storage access, resource decoding, or
GPU resource creation.

| Failure                         | Current behavior                    |
| ------------------------------- | ----------------------------------- |
| Invalid filesystem asset path   | Loading throws an exception         |
| Missing or unreadable file      | Loading throws an exception         |
| Initial texture loading failure | `getTexture()` throws an exception  |
| Missing cached texture source   | Existing cached texture is retained |
| Failed texture hot reload       | Previous texture is retained        |
| Watch callback failure          | Exception is caught and logged      |
| Duplicate texture cache key     | Existing cached texture is returned |

Applications should handle failures according to the importance of each asset.

For required resources, initialization failure may require aborting application
startup.

For optional resources, applications can provide fallback textures, default
configuration values, or alternative interface content.

Flint does not automatically create a substitute texture when an initial asset
load fails.

### Troubleshooting

If an asset cannot be loaded:

- Verify the application's working directory.
- Check the configured asset root.
- Ensure the asset path is relative to that root.
- Verify filename capitalization.
- Confirm the asset exists in the distributed application.
- Check that its format is supported by the relevant resource-loading subsystem.
- Review engine and application log output.

For hot-reload problems, verify that asset hot reload is enabled and that the
configured loader reports revision changes correctly.

## Further Reading

- [Getting Started](getting-started.md)
- [Architecture and Lifecycle](architecture.md)
- [Rendering](rendering.md)
