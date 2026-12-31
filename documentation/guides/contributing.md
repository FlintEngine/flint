# Contributing to the Documentation {#contributing}

## Overview

Flint's documentation is maintained alongside the engine source code.

Contributions that improve accuracy, clarify engine behavior, expand examples,
or address missing documentation are welcome.

Documentation should describe the engine's current implementation rather than
its intended future behavior.

## Documentation Structure

```text
documentation/
├── index.md
├── guides/
├── examples/
├── images/
├── legal/
└── themes/
```

| Location                  | Purpose                                     |
| ------------------------- | ------------------------------------------- |
| `documentation/index.md`  | Documentation homepage and navigation       |
| `documentation/guides/`   | Conceptual guides and development workflows |
| `documentation/examples/` | Practical engine usage examples             |
| `documentation/images/`   | Screenshots, illustrations, and diagrams    |
| `documentation/legal/`    | Licensing information                       |
| `documentation/themes/`   | Documentation themes and customization      |
| `include/flint/`          | Public API reference documentation          |
| `.doxygen`                | Doxygen configuration                       |

The API reference is generated from documentation comments in Flint's public C++
headers.

## Documentation Guidelines

When contributing documentation:

- Verify API names, signatures, and behavior against the current source.
- Describe ownership, resource lifetimes, and error conditions.
- Specify units and coordinate systems where applicable.
- Distinguish supported functionality from planned features.
- Prefer concise, working examples over illustrative pseudocode.
- Use consistent terminology throughout the documentation.
- Link to existing guides rather than duplicating their contents.
- Document relevant platform and toolchain limitations.

Examples should use Flint's public interfaces unless they specifically describe
engine internals.

## Writing Guides

Guides are written in Markdown and processed by Doxygen.

Each guide should define a unique page identifier.

```markdown
# Example Guide {#example-guide}
```

Page identifiers allow other documentation pages to reference the guide without
relying on generated HTML filenames.

Preserve existing page identifiers when updating guides to avoid breaking
references.

### Linking Documentation

Related guides can be referenced using relative Markdown links:

```markdown
See [Rendering](rendering.md).
```

Doxygen references can also be used to link pages:

```text
\ref rendering "Rendering"
```

Use `\subpage` when adding a guide to the documentation navigation hierarchy:

```text
\subpage example-guide "Example Guide"
```

Public API symbols can be referenced directly:

```text
\ref Flint::Application
\ref Flint::StateManager
```

### Code Examples

Use fenced code blocks with the appropriate language identifier.

```cpp
Flint::FlintConfig config;

config.app.windowTitle = "Hello, Flint!";
```

Examples should be verified against the engine version being documented and
compiled whenever possible.

When an example represents only part of an application, clearly identify where
the code belongs.

### Images and Diagrams

Store guide-specific images in:

```text
documentation/images/guides/
```

Use descriptive filenames and alternative text.

```markdown
![A minimal Flint application](getting-started-minimal-example.png)
```

Ensure the image directory is included in Doxygen's `IMAGE_PATH` configuration
when referencing images by filename.

Graphviz diagrams can be embedded directly using Doxygen's `\dot` and `\enddot`
commands.

```text
\dot
digraph Example {
  graph [fontname="Helvetica"];
  node [shape=box, fontname="Helvetica"];
  edge [fontname="Helvetica"];

  Application -> StateManager;
  StateManager -> State;
}
\enddot
```

Diagrams describing engine behavior should be verified against the corresponding
implementation.

## Public API Documentation

Public API documentation is maintained in the engine's headers under
`include/flint/`.

Flint uses Doxygen documentation comments.

```cpp
/**
 * @brief Advances the state simulation.
 *
 * @param deltaTime Elapsed time in seconds.
 */
virtual void update(float deltaTime) = 0;
```

Document relevant information using the appropriate Doxygen commands.

| Command    | Purpose                                       |
| ---------- | --------------------------------------------- |
| `@brief`   | Short description                             |
| `@param`   | Function parameter description                |
| `@return`  | Return value description                      |
| `@pre`     | Preconditions required by the caller          |
| `@note`    | Additional behavior or implementation details |
| `@warning` | Important limitations or usage hazards        |
| `@see`     | Related API references                        |

API comments should explain the interface contract and important usage
requirements rather than simply restating the declaration.

## Building the Documentation

### Prerequisites

The documentation build requires:

- Git.
- Doxygen.
- Graphviz.
- The Doxygen Awesome CSS theme.

The documentation theme is included as a Git submodule.

Initialize the repository's submodules if necessary:

```sh
git submodule update --init --recursive
```

Verify that Doxygen and Graphviz are available on PATH:

```sh
doxygen --version
dot -V
```

### Generate the Documentation

From the repository root:

```sh
doxygen .doxygen
```

Doxygen generates the HTML documentation and XML API reference under:

```text
docs/
├── html/
└── xml/
```

Open `docs/html/index.html` to view the generated documentation.

Building the engine itself is not required to generate the documentation.

### Preview Locally

If Python is installed, the generated documentation can also be served through a
local HTTP server.

From the repository root:

```sh
python -m http.server 3000 --directory docs/html
```

Open `http://localhost:3000` in a browser.

Regenerate the documentation after modifying the source files and refresh the
browser to preview the changes.

### Build Warnings

Review Doxygen's output for warnings related to:

- Unresolved API references.
- Missing images.
- Invalid documentation commands.
- Undocumented function parameters.
- Duplicate page identifiers.
- Graphviz diagram generation.

A successful documentation build does not necessarily mean that every reference
or example is correct.

Verify the affected pages in the generated HTML output.

## Licensing

Flint uses REUSE to manage copyright and licensing information.

Licensing metadata for documentation Markdown files is maintained centrally in
`REUSE.toml`.

Do not add individual SPDX comments to Markdown files already covered by the
repository's REUSE annotations.

New images, illustrations, and other documentation assets must include
appropriate copyright and licensing information.

This can be provided through an applicable `REUSE.toml` annotation or a
corresponding `.license` file.

Only include assets that can legally be distributed with the documentation.

See \ref legal-and-licensing "Legal & Licensing".

## Continuous Integration and Publishing

The documentation website is generated and published through GitHub Actions and
GitHub Pages.

The documentation workflow is defined in:

```text
.github/workflows/documentation.yml
```

The workflow runs when relevant documentation sources, public headers, or
documentation configuration files are updated on the `master` branch.

It can also be triggered manually.

Generated documentation under `docs/` is excluded from version control and
should not be committed.

Contributors should modify the source Markdown files, public header comments, or
documentation configuration instead of editing generated HTML files.

## Submitting Documentation Changes

Documentation changes should be submitted through a dedicated branch and pull
request.

Before submitting a pull request:

- Verify the documented behavior against the source code.
- Compile or execute code examples where possible.
- Generate the documentation locally.
- Review the affected pages in a browser.
- Confirm that links, images, and diagrams render correctly.
- Verify licensing metadata for new files.
- Run the repository's configured pre-commit checks.
- Exclude generated documentation and unrelated changes.

Use descriptive commit messages, for example:

```text
docs: expand state management guide
```

```text
docs: document FLML layout properties
```

Keep documentation changes focused on their intended subject.

If a documentation review reveals an engine bug, report it separately rather
than documenting behavior that the engine does not currently implement.

## Further Reading

- [Getting Started](getting-started.md)
- [Architecture and Lifecycle](architecture.md)
- [Doxygen Manual](https://www.doxygen.nl/manual/)
- [Graphviz Documentation](https://graphviz.org/documentation/)
- [REUSE Specification](https://reuse.software/spec/)
