#include "flint/camera/camera.h"

#include <algorithm>

namespace Flint {
  Camera::Camera(Vec2f viewSize, Vec2f worldSize) {
    SDL_CAMERA_PREFIX(Camera_Init)(&m_camera, static_cast<int>(viewSize.x),
                                   static_cast<int>(viewSize.y));
    m_camera.bounds = {0, 0, worldSize.x, worldSize.y};
    updateViewRect();
  }

  void Camera::setTargetCenter(Vec2f center) {
    SDL_CAMERA_PREFIX(Camera_Follow)(&m_camera, center.x, center.y);
    updateViewRect();
  }

  void Camera::setViewSize(Vec2f size) {
    m_camera.screen_w = static_cast<int>(size.x);
    m_camera.screen_h = static_cast<int>(size.y);
    updateViewRect();
  }

  void Camera::setWorldSize(Vec2f size) {
    m_camera.bounds = {0, 0, size.x, size.y};
    updateViewRect();
  }

  void Camera::update(float smoothing) {
    m_camera.lerp = std::clamp(smoothing, 0.f, 1.f);
  }

  SDL_FRect Camera::getViewRect() const {
    return m_viewRect;
  }

  Vec2f Camera::getCenter() const {
    return {m_camera.x + m_viewRect.w * 0.5f, m_camera.y + m_viewRect.h * 0.5f};
  }

  void Camera::apply(SDL_Renderer *ren) {
    SDL_CAMERA_PREFIX(Camera_ApplyToRenderer)(&m_camera, ren);
  }

  Vec2f Camera::screenToWorld(const Vec2f &sp, const Vec2i &screen) const {
    return {m_camera.x + sp.x / m_camera.zoom, m_camera.y + sp.y / m_camera.zoom};
  }

  Vec2f Camera::worldToScreen(const Vec2f &wp, const Vec2i &screen) const {
    SDL_FRect r = SDL_CAMERA_PREFIX(Camera_WorldToScreen)(&m_camera, {wp.x, wp.y, 0, 0});
    return {r.x, r.y};
  }

  void Camera::setZoom(float zoom) {
    m_camera.zoom = std::max(0.01f, zoom);
    updateViewRect();
  }

  float Camera::getZoom() const {
    return m_camera.zoom;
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
    m_camera.lerp = std::clamp(smoothing, 0.f, 1.f);
    SDL_CAMERA_PREFIX(Camera_Follow)(&m_camera, centre.x, centre.y);
    updateViewRect();
  }

  void Camera::updateViewRect() {
    m_viewRect.x = m_camera.x;
    m_viewRect.y = m_camera.y;
    m_viewRect.w = m_camera.screen_w / m_camera.zoom;
    m_viewRect.h = m_camera.screen_h / m_camera.zoom;
  }
}