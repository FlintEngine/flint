// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include <SDL3/SDL_rect.h>

#include <algorithm>
#include <optional>

namespace Flint {
  /**
   * @brief Generic 2-D vector with arithmetic operators.
   *
   * @tparam T Element type (typically int or float).
   */
  template <typename T>
  struct Vec2 {
      T x, y;

      Vec2 operator+(T scalar) {
        return {x + scalar, y + scalar};
      }

      Vec2 operator+(const Vec2 &other) const {
        return {x + other.x, y + other.y};
      }

      Vec2 operator-(T scalar) {
        return {x - scalar, y - scalar};
      }

      Vec2 operator-(const Vec2 &other) const {
        return {x - other.x, y - other.y};
      }

      Vec2 operator*(T scalar) const {
        return {x * scalar, y * scalar};
      }

      Vec2 operator*(const Vec2 &other) const {
        return {x * other.x, y * other.y};
      }

      Vec2 operator/(T scalar) const {
        return {x / scalar, y / scalar};
      }

      Vec2 operator/(const Vec2 &other) const {
        return {x / other.x, y / other.y};
      }

      Vec2 &operator+=(const Vec2 &other) {
        x += other.x;
        y += other.y;
        return *this;
      }

      Vec2 &operator-=(const Vec2 &other) {
        x -= other.x;
        y -= other.y;
        return *this;
      }

      Vec2 &operator*=(T scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
      }

      Vec2 &operator/=(T scalar) {
        x /= scalar;
        y /= scalar;
        return *this;
      }

      bool operator==(const Vec2 &other) const = default;
  };

  using Vec2i = Vec2<int>;
  using Vec2f = Vec2<float>;

  /**
   * @brief Generic axis-aligned rectangle defined by a position and size.
   *
   * @tparam T Element type (typically int or float).
   */
  template <typename T>
  struct Rect {
      union {
#if defined(__GNUC__) || defined(__clang__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wpedantic"
#endif
          struct {
              Vec2<T> position; /**< Top-left corner of the rectangle. */
              Vec2<T> size;     /**< Width (x) and height (y) of the rectangle. */
          };

          struct {
              T x, y, w, h;
          };
#if defined(__GNUC__) || defined(__clang__)
  #pragma GCC diagnostic pop
#endif
      };

      Rect() = default;

      /**
       * @brief Construct a Rect from explicit position and size.
       *
       * @param position Top-left corner.
       * @param size     Dimensions (width, height).
       */
      Rect(Vec2<T> position, Vec2<T> size)
        : position(position),
          size(size) {
      }

      Rect(T x, T y, T w, T h)
        : x(x),
          y(y),
          w(w),
          h(h) {
      }

      /**
       * @brief Compute the intersection with another rectangle.
       *
       * @param other Rectangle to intersect with.
       * @return The overlapping region, or std::nullopt if the rectangles do not overlap.
       */
      std::optional<Rect<T>> findIntersection(const Rect<T> &other) const {
        T x1 = std::max(position.x, other.position.x);
        T y1 = std::max(position.y, other.position.y);
        T x2 = std::min(position.x + size.x, other.position.x + other.size.x);
        T y2 = std::min(position.y + size.y, other.position.y + other.size.y);

        if (x2 > x1 && y2 > y1) {
          return Rect<T>{
              {     x1,      y1},
              {x2 - x1, y2 - y1}
          };
        }
        return std::nullopt;
      }

      /**
       * @brief Test whether @p point lies inside the rectangle (half-open interval).
       *
       * @param point Point to test.
       * @return true if the point is inside [position, position+size).
       */
      bool contains(const Vec2<T> &point) const {
        return point.x >= position.x && point.x < position.x + size.x && point.y >= position.y &&
               point.y < position.y + size.y;
      }

      /**
       * @brief Convert to the corresponding SDL rectangle type.
       *
       * Returns SDL_Rect for int instantiations and SDL_FRect for float.
       */
      auto toNative() const {
        if constexpr (std::is_same_v<T, int>) {
          return SDL_Rect{static_cast<int>(position.x), static_cast<int>(position.y),
                          static_cast<int>(size.x), static_cast<int>(size.y)};
        } else {
          return SDL_FRect{position.x, position.y, size.x, size.y};
        }
      }

      /**
       * @brief Construct a Rect from an SDL_Rect.
       *
       * @param rect Source SDL rectangle.
       */
      static auto fromNative(const SDL_Rect &rect) {
        if constexpr (std::is_same_v<T, int>) {
          return Rect<T>{
              {rect.x, rect.y},
              {rect.w, rect.h}
          };
        } else {
          return Rect<T>{
              {static_cast<T>(rect.x), static_cast<T>(rect.y)},
              {static_cast<T>(rect.w), static_cast<T>(rect.h)}
          };
        }
      }

      /**
       * @brief Return this rect as an optional, or nullopt if it has zero/negative area.
       *
       * @return This rect wrapped in std::optional, or std::nullopt if degenerate.
       */
      std::optional<Rect> getGlobalBounds() const {
        if (size.x <= 0 || size.y <= 0) {
          return std::nullopt;
        }
        return *this;
      }
  };

  using IntRect = Rect<int>;
  using FloatRect = Rect<float>;
}
