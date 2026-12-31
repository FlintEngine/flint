# Third-Party Notices {#third-party-notices}

Flint Engine is MIT-licensed. See the
[LICENSE](https://github.com/manuelosorio/flint-engine/blob/master/LICENSE)
file for the complete license terms.

Flint also uses, embeds, or builds against third-party libraries,
assets, and development tools governed by their respective licenses.

> **Release packaging note:** Redistribution requirements depend
> on the components actually included in an application's build
> and distribution. Additional dependencies may be incorporated
> depending on the platform, build configuration, and enabled features.

## Runtime Components

| Component | Version / Revision | License | Purpose |
|---|---|---|---|
| SDL3 | `release-3.4.12` | Zlib | Platform integration, GPU rendering, windowing, and input |
| SDL3_image | `release-3.4.4` | Zlib | Image decoding and texture loading |
| SDL3_ttf | `release-3.2.2` | Zlib | Font loading and text rendering |
| SDL3_mixer | `release-3.2.4` | Zlib | Audio playback and mixing |
| spdlog | `v1.17.0` | MIT | Logging |
| {fmt} | Bundled with spdlog | MIT WITH fmt-exception | String formatting |
| tinyxml2 | `11.0.0` | Zlib | FLML document parsing |
| Noto Sans Regular | `2.015` | OFL-1.1 | Embedded default UI font |

## Development and Documentation Components

| Component | Version / Revision | License | Purpose |
|---|---|---|---|
| Doctest | `2.5.0` | MIT | Automated C++ testing |
| Premake | `5.0.0-beta3` | BSD-3-Clause | Build-system generation |
| Doxygen Awesome CSS | Pinned Git submodule revision | MIT | Documentation website theme |

Development and documentation components are not necessarily
incorporated into applications built with Flint.

Their redistribution requirements apply when the corresponding
components are included in a distributed package or website.

## Component Details

### SDL3

- **Source:** https://github.com/libsdl-org/SDL
- **Copyright:** Copyright (C) 1997-2026 Sam Lantinga
- **License:** Zlib

### SDL3_image

- **Source:** https://github.com/libsdl-org/SDL_image
- **Copyright:** Copyright (C) 1997-2026 Sam Lantinga
- **License:** Zlib

### SDL3_ttf

- **Source:** https://github.com/libsdl-org/SDL_ttf
- **Copyright:** Copyright (C) 1997-2025 Sam Lantinga
- **License:** Zlib

### SDL3_mixer

- **Source:** https://github.com/libsdl-org/SDL_mixer
- **Copyright:** Copyright (C) 1997-2026 Sam Lantinga
- **License:** Zlib

### spdlog

- **Source:** https://github.com/gabime/spdlog
- **Copyright:** Copyright (c) 2016 - present, Gabi Melman and spdlog contributors
- **License:** MIT

### {fmt}

- **Source:** https://github.com/fmtlib/fmt
- **Copyright:** Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
- **License:** MIT WITH fmt-exception

Flint uses the {fmt} implementation bundled with spdlog.

The exact {fmt} revision depends on the selected spdlog revision.

### tinyxml2

- **Source:** https://github.com/leethomason/tinyxml2
- **Project author:** Lee Thomason
- **License:** Zlib

### Noto Sans Regular

- **Source:** https://fonts.google.com/noto/specimen/Noto+Sans
- **Embedded at:** `src/fonts/noto-sans-regular.cpp`
- **Copyright:** Copyright 2022 The Noto Project Authors (https://github.com/notofonts/latin-greek-cyrillic)
- **License:** OFL-1.1
- **Modification:** Unmodified font embedded as binary data

### Doctest

- **Source:** https://github.com/doctest/doctest
- **Copyright:** Copyright (c) 2016-2023 Viktor Kirilov
- **License:** MIT

Doctest is used by Flint's automated test suite and is not
required by ordinary applications consuming the engine.

### Premake

- **Source:** https://github.com/premake/premake-core
- **Copyright:** Copyright (c) 2003-2022 Jess Perkins and individual contributors
- **License:** BSD-3-Clause

Premake is build tooling and is not incorporated into an
application merely because it was used to generate its
build files.

### Doxygen Awesome CSS

- **Source:** https://github.com/jothepro/doxygen-awesome-css
- **Copyright:** Copyright (c) 2021 - 2023 jothepro
- **License:** MIT

Doxygen Awesome CSS provides the theme used by Flint's
documentation website.

It is maintained as a Git submodule under
`documentation/themes/doxygen-awesome/`.

## Build-Dependent and Transitive Dependencies

Flint's SDL extension libraries can incorporate additional
third-party components.

The exact dependency set varies according to:

- Target operating system and architecture.
- Enabled image, audio, and font backends.
- Available system libraries.
- Vendored dependency configuration.
- Static or shared library linkage.
- Compiler and runtime libraries.

The dependency configuration is maintained in
`cmake/Dependencies.cmake`.

### SDL3_image

Flint enables vendored SDL3_image dependencies on Windows.

AVIF support is explicitly disabled in Flint's CMake
configuration.

Other enabled image decoding backends may incorporate
additional third-party libraries.

On Linux and macOS, dependency selection follows the
applicable upstream configuration unless explicitly overridden.

### SDL3_ttf

Flint enables vendored SDL3_ttf dependencies on Windows
and macOS.

Depending on the enabled configuration, these builds may
incorporate components such as:

- FreeType.
- HarfBuzz.
- PlutoSVG.
- PlutoVG.

On Linux, the applicable upstream dependency configuration
determines whether system or vendored dependencies are used.

### SDL3_mixer

Flint explicitly disables vendored SDL3_mixer dependencies.

The audio codecs and supporting libraries incorporated into
a build depend on the enabled backends, bundled implementations,
and available system libraries.

### spdlog

Flint builds spdlog as a static library using its bundled
{fmt} implementation.

The selected spdlog revision determines the bundled
{fmt} revision.

### Compiler Runtime Libraries

Applications may also redistribute compiler runtime libraries.

For example, Windows applications built using MinGW GCC
or Clang may require additional runtime DLLs.

These libraries are separate components governed by their
respective licenses.

Review the licensing requirements of any compiler runtimes
included in an application distribution.

### Dependency Inventory

This document does not provide an exhaustive inventory of
every possible transitive dependency.

For redistribution, consult the dependency configuration,
build output, and license files corresponding to the
specific build being distributed.

## License Materials Included with Flint

Standard license texts used by the repository are stored in
[`LICENSES/`](https://github.com/manuelosorio/flint-engine/tree/master/LICENSES).

These include:

- `Zlib.txt`
- `MIT.txt`
- `OFL-1.1.txt`
- `BSD-3-Clause.txt`
- `CC0-1.0.txt`

Standard SPDX license texts are not a substitute for
component-specific copyright and license notices.

The appropriate notices must also be preserved where
required by the corresponding license.

## Installed SDK License Materials

Flint's CMake installation process includes license materials
and third-party notices with the SDK.

Using the default installation directory layout, these
materials are located under:

```text
share/licenses/
├── Flint/
├── SDL3/
├── SDL3_image/
├── SDL3_ttf/
└── SDL3_mixer/
```

The Flint-specific directory includes:

- Flint's MIT license.
- This third-party notices document.
- Repository license texts.
- The spdlog license.
- The bundled {fmt} license.
- The tinyxml2 license.
- The Noto Sans copyright notice and OFL license.

When the corresponding vendored SDL3_ttf dependencies are
present, Flint also installs license materials for FreeType,
HarfBuzz, PlutoSVG, and PlutoVG.

SDL extension libraries may install additional license
materials for their enabled optional dependencies.

License installation is coordinated through Flint's
`cmake/Licenses.cmake` and the installation rules of its
dependencies.

The installed license directory assists with redistribution
but should not be treated as an exhaustive compliance
inventory for every application.

## Redistribution Considerations

The following sections summarize important considerations
for licenses used by Flint.

The original license texts remain authoritative.

### Zlib

The Zlib license permits commercial use, modification,
and redistribution.

The origin of the software must not be misrepresented,
modified source versions must be identified appropriately,
and required notices must be retained in source distributions.

Product attribution is appreciated but is not required
by the Zlib license.

### MIT

The MIT license permits commercial use, modification,
distribution, and integration into proprietary software.

The applicable copyright and permission notices must be
preserved when distributing copies or substantial portions
of the licensed software.

### MIT WITH fmt-exception

The bundled {fmt} implementation uses the MIT license
with an additional exception.

The exception permits redistribution of certain portions
embedded into compiled object code without the corresponding
copyright and permission notices.

Redistribution of source code and other copies outside
the exception remains subject to the MIT license terms.

### BSD-3-Clause

The BSD 3-Clause license requires applicable copyright
notices, license conditions, and disclaimers to be preserved
in source and binary redistributions.

The names of copyright holders or contributors may not
be used to endorse derived products without permission.

For Premake, these requirements apply when distributing
Premake itself, rather than merely using it as a build tool.

### SIL Open Font License 1.1

Noto Sans Regular is distributed under the SIL Open Font
License 1.1.

The font may be bundled, embedded, and redistributed as
part of an application.

The applicable font copyright notice and license materials
must be preserved.

The font may not be sold by itself.

Bundling the font does not require the application itself
to be licensed under the OFL.

## Preparing an Application Distribution

Before distributing an application built with Flint:

1. Identify the exact engine version and build configuration.
2. Determine which third-party libraries and assets are
   incorporated into the distribution.
3. Identify additional system, vendored, and compiler
   runtime dependencies being redistributed.
4. Retain applicable copyright notices and license texts.
5. Include any additional materials required by the
   corresponding licenses.
6. Verify that the final distribution contains the
   required notices.

Both statically linked and dynamically linked components
must be considered when determining the licensing
requirements of a distribution.

## Source Tree Licensing

Flint uses REUSE and SPDX annotations to identify the
licensing terms applicable to repository files.

Dependencies obtained through CMake FetchContent,
downloaded during configuration, or installed through
system package managers are not necessarily part of
Flint's version-controlled source tree.

Their absence from the repository's REUSE-generated
inventory does not mean they are absent from the
compiled engine or an application distribution.

See \ref legal-and-licensing "Legal & Licensing"
for additional information about Flint's own licensing.
