// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {

  /**
   * @enum PrimitiveType
   * @brief Topology interpretation mode for point and line vertex arrays.
   */
  enum class PrimitiveType {
    Points, /**< Vertices are rendered as individual independent points. */
    Lines,  /**< Vertices are paired sequentially as independent line segments (0-1, 2-3, etc.). */
    LineStrip /**< Vertices form a connected polyline path (0-1-2-3-...). */
  };

  /**
   * @struct PrimitiveVertex
   * @brief Public user-facing vertex representation for point and line primitives.
   *
   * Used by high-level API constructs (such as PrimitiveArray) to specify colored 2-D lines/points.
   * RenderQueue transforms these into internal GPULineVertex units before uploading to GPU VBOs.
   *
   * @see GPULineVertex
   */
  struct PrimitiveVertex {
      Vec2f position;  ///< World-space 2-D vertex position.
      Color color;     ///< RGBA color assigned to vertex.
  };

}