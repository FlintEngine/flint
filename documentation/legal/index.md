# Legal & Licensing {#legal-and-licensing}

## Flint Engine License

Flint Engine is distributed under the **MIT License**, except
where otherwise indicated.

The MIT License permits:

- Personal and commercial use.
- Modification of the engine.
- Distribution of original and modified versions.
- Integration into open-source and proprietary applications.

The applicable copyright and permission notices must be
preserved as required by the license.

Flint is provided without warranty. See the
[LICENSE](https://github.com/manuelosorio/flint-engine/blob/master/LICENSE)
file for the complete license terms and disclaimer.

## Third-Party Components

Flint uses, embeds, and builds against third-party libraries,
fonts, and development tools distributed under their own
licenses.

These components retain their respective licensing terms.

See the \ref third-party-notices "Third-Party Notices" for
component information, license identifiers, copyright notices,
and redistribution considerations.

Additional dependencies may be incorporated depending on the
target platform, compiler, enabled features, and build configuration.

## Source Licensing Metadata

Flint uses [REUSE](https://reuse.software/) and SPDX identifiers
to maintain machine-readable licensing information throughout
the repository.

Licensing information is maintained through:

- File-specific SPDX annotations.
- The repository's [REUSE.toml](https://github.com/manuelosorio/flint-engine/blob/master/REUSE.toml) configuration.
- License texts in the [LICENSES/](https://github.com/manuelosorio/flint-engine/tree/master/LICENSES) directory.
- Applicable third-party copyright and license notices.

The license assigned to an individual file or asset may differ
from the engine's primary MIT license.

## Logos and Branding

Flint's logos, icons, and branding assets are subject to
separate licensing terms.

Assets identified by `LicenseRef-All-Rights-Reserved` in the
repository's licensing metadata are not distributed under
the engine's MIT License.

Permission to use, modify, or distribute the engine does not
automatically grant permission to reuse separately licensed
branding assets.

Consult the applicable asset-specific licensing information
before reproducing or redistributing these materials.

## Distributing Applications Built with Flint

Applications developed using Flint are not required by Flint's
MIT License to release their own source code under the MIT License.

Developers are responsible for complying with the licenses of
the components incorporated into their distributed applications.

Before distributing an application:

- Identify the engine libraries and dependencies being shipped.
- Preserve applicable copyright and license notices.
- Include required licensing materials for bundled fonts,
  codecs, libraries, and other assets.
- Review the licensing requirements of any additional
  build-dependent or transitive dependencies.

Redistribution requirements depend on the contents of the
actual application package, including statically linked,
dynamically linked, and embedded components.

Consult the \ref third-party-notices "Third-Party Notices"
and the applicable component licenses when preparing a release.
