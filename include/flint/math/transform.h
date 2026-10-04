// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/math/types.h"

namespace Flint {
  /**
   * @brief Holds the 2-D transform components for a game object.
   *
   * Combines position, rotation, scale, and a local pivot (origin) into a
   * single plain-data struct.  Pass to buildModelMatrix() to produce the
   * corresponding GPU matrix.
   */
  struct Transform {
      Vec2f position{0.f, 0.f}; /**< World-space translation. */
      float rotation = 0.f;     /**< Rotation angle in radians (counter-clockwise). */
      Vec2f scale{1.f, 1.f};    /**< Per-axis scale factors. */
      Vec2f origin{0.f, 0.f};   /**< Local pivot point (subtracted before rotation). */
  };
}
