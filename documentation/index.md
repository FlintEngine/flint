# Flint Engine {#mainpage}

Flint is a modular, open-source **C++20 2D game engine** built on SDL3.

Flint provides application lifecycle management, GPU rendering, input, audio,
asset management, retained-mode user interfaces, and game-module hot reload
while allowing developers to organize their own gameplay systems.

> **Alpha notice:** Flint is under active development. Public APIs and ABI
> compatibility may change between releases.

## Getting Started

Learn how to build Flint, install the SDK, and create your first application.

- \subpage getting-started "Getting Started"
- \subpage architecture "Architecture and Lifecycle"
- \subpage examples "Examples"

## Engine Systems

Explore Flint's individual runtime systems and their public interfaces.

- \subpage rendering "Graphics and Rendering"
- \subpage assets "Assets and Packaging"
- \subpage input-window "Input and Windows"
- \subpage state-management "State Management"
- \subpage ui-and-flml "UI and FLML"

## Advanced Development

Explore additional development workflows and engine integration.

- \subpage game-module-hot-reload "Game Module Hot Reload"

## API Reference

The API reference is generated directly from Flint's public headers under
`include/flint`.

Use the site navigation to browse classes, namespaces, files, and their
associated documentation.

## Contributing

- \subpage contributing "Contributing to the Documentation"

## Legal & Licensing

- \subpage legal-and-licensing "Legal & Licensing"

## Project Status

Flint is currently in pre-1.0 development.

When integrating Flint into an application, use a specific release tag or commit
and consult the documentation corresponding to that version.
