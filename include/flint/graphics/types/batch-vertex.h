// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {

  /**
   * @struct BatchVertex
   * @brief Vertex structure for the primary geometry quad pipeline.
   *
   * Represents a single vertex in the batched geometry stream. Memory alignment is strictly
   * verified by static assertion to ensure a 28-byte stride matching GPU vertex buffer layout
   * declarations.
   *
   * **Field Layout (28 bytes total):**
   * - `position`: 2 x float32 = 8 bytes
   * - `uv`: 2 x float32 = 8 bytes
   * - `color`: 4 x uint8 = 4 bytes
   * - `shapeParams`: 2 x float32 = 8 bytes
   *
   * **Dual Use of `shapeParams`:**
   * - **Procedural SDF Shapes (Circles / Rings):** Encodes `{radius, innerRadius}` in world-space
   * units.
   * - **Standard Textures / Solid Quads:** Set to `{0.0f, 0.0f}`.
   */
  struct BatchVertex {
      Vec2f position;     ///< World-space 2-D vertex coordinates.
      Vec2f uv;           ///< Normalized texture coordinates in range [0, 1].
      Color color;        ///< RGBA color tint applied to vertex.
      Vec2f shapeParams;  ///< Dual-purpose SDF parameters ({radius, innerRadius} or {0, 0}).
  };

  static_assert(sizeof(BatchVertex) == 28,
                "BatchVertex layout drifted — BatchPipeline declares a 28-byte stride");

  /**
   * @struct GPULineVertex
   * @brief Internal vertex structure sent directly to line/point primitive shaders.
   *
   * Unlike the public PrimitiveVertex type, GPULineVertex holds normalized device coordinates (NDC)
   * and float-based RGBA channels prepared by the RenderQueue transformation pass.
   *
   * @see PrimitiveVertex
   */
  struct GPULineVertex {
      float pos[2];    ///< Normalized device coordinates (NDC) in range [-1, 1].
      float color[4];  ///< Normalized RGBA color channels in range [0.0, 1.0].
  };

}