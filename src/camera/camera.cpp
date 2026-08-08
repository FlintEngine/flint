// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/camera/camera.h"

#include <algorithm>

namespace Flint {
  Camera::Camera(Vec2f viewSize, Vec2f worldSize) {
    m_screenW = static_cast<int>(viewSize.x);
    m_screenH = static_cast<int>(viewSize.y);
    m_bounds = {0.f, 0.f, worldSize.x, worldSize.y};

    updateViewRect();
  }

  void Camera::setTargetCenter(Vec2f center) {
    follow(center.x, center.y);
    updateViewRect();
  }

  void Camera::setViewSize(Vec2f size) {
    m_screenW = static_cast<int>(size.x);
    m_screenH = static_cast<int>(size.y);
    updateViewRect();
  }

  void Camera::setWorldSize(Vec2f size) {
    m_bounds = {0.f, 0.f, size.x, size.y};
    updateViewRect();
  }

  void Camera::update(float smoothing) {
    m_lerp = std::clamp(smoothing, 0.f, 1.f);
  }

  FloatRect Camera::getViewRect() const {
    return m_viewRect;
  }

  Vec2f Camera::getCenter() const {
    return {m_x + m_viewRect.w * 0.5f, m_y + m_viewRect.h * 0.5f};
  }

  Vec2f Camera::screenToWorld(const Vec2f &sp, const Vec2i &screen) const {
    return {m_x + sp.x / m_zoom, m_y + sp.y / m_zoom};
  }

  void Camera::setZoom(float zoom) {
    m_zoom = std::max(0.01f, zoom);
    updateViewRect();
  }

  float Camera::getZoom() const {
    return m_zoom;
  }

  void Camera::followClamped(const Vec2f &targetPos, const Vec2i &bufferSize,
                             const Vec2i &mapPixelSize, float smoothing) {
    Vec2f centre = targetPos;

    float halfViewX = bufferSize.x * 0.5f;
    float left = halfViewX;
    float right = mapPixelSize.x - halfViewX;

    if (right <= left) {
      centre.x = mapPixelSize.x * 0.5f;
    } else {
      centre.x = std::clamp(centre.x, left, right);
    }

    float halfViewY = bufferSize.y * 0.5f;
    float top = halfViewY;
    float bottom = mapPixelSize.y - halfViewY;

    if (bottom <= top) {
      centre.y = mapPixelSize.y * 0.5f;
    } else {
      centre.y = std::clamp(centre.y, top, bottom);
    }
    m_lerp = std::clamp(smoothing, 0.f, 1.f);
    follow(centre.x, centre.y);
    updateViewRect();
  }

  void Camera::clampToBounds() {
    if (m_bounds.w > 0 && m_bounds.h > 0) {
      const float viewW = m_screenW / m_zoom;
      const float viewH = m_screenH / m_zoom;
      const float maxX = m_bounds.x + m_bounds.w - viewW;
      const float maxY = m_bounds.y + m_bounds.h - viewH;

      if (m_x < m_bounds.x) {
        m_x = m_bounds.x;
      }
      if (m_y < m_bounds.y) {
        m_y = m_bounds.y;
      }
      if (m_x > maxX) {
        m_x = maxX;
      }
      if (m_y > maxY) {
        m_y = maxY;
      }
    }
  }

  void Camera::follow(float targetX, float targetY) {
    const float desiredX = targetX - (m_screenW / (2.f * m_zoom));
    const float desiredY = targetY - (m_screenH / (2.f * m_zoom));

    m_x += (desiredX - m_x) * m_lerp;
    m_y += (desiredY - m_y) * m_lerp;

    clampToBounds();
  }

  void Camera::updateViewRect() {
    m_viewRect.x = m_x;
    m_viewRect.y = m_y;
    m_viewRect.w = m_screenW / m_zoom;
    m_viewRect.h = m_screenH / m_zoom;
  }
}