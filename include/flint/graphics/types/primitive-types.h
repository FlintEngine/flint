#pragma once
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {
  /**
   * @brief Primitive topology type used by PrimitiveArray.
   */
  enum class PrimitiveType {
    Points,   /**< Each vertex is an independent point. */
    Lines,    /**< Vertices are paired as independent line segments. */
    LineStrip /**< Vertices form a connected polyline. */
  };

  /**
   * @brief A single vertex with a 2-D position and an RGBA color.
   */
  struct PrimitiveVertex {
      Vec2f position;
      Color color;
  };
}