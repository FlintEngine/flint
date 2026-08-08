// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include <cstdint>

namespace Flint {
  /**
   * @brief RGBA color with 8-bit unsigned components.
   *
   * Component values range from 0 (none) to 255 (full).  Alpha defaults to
   * fully opaque (255) when not specified.
   */
  struct Color {
      unsigned char r, g, b, a;

      constexpr Color()
        : r(0),
          g(0),
          b(0),
          a(255) {
      }

      /**
       * @brief Construct a color from explicit RGBA components.
       *
       * @param r Red   channel [0, 255].
       * @param g Green channel [0, 255].
       * @param b Blue  channel [0, 255].
       * @param a Alpha channel [0, 255] (255 = fully opaque).
       */
      constexpr Color(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
        : r(r),
          g(g),
          b(b),
          a(a) {
      }

      constexpr bool operator==(const Color &other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
      }
  };

  /**
   * @brief Predefined named color constants.
   */
  namespace Colors {
    constexpr Color white{255, 255, 255, 255};
    constexpr Color black{0, 0, 0, 255};
    constexpr Color red{255, 0, 0, 255};
    constexpr Color green{0, 255, 0, 255};
    constexpr Color blue{0, 0, 255, 255};
    constexpr Color yellow{255, 255, 0, 255};
    constexpr Color cyan{0, 255, 255, 255};
    constexpr Color magenta{255, 0, 255, 255};
    constexpr Color transparent{0, 0, 0, 0};
  }
}