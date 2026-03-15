#pragma once
#ifndef SDL_CAMERA_STATIC
  #define SDL_CAMERA_STATIC

  #include <SDL3/SDL.h>

  #ifdef __cplusplus
extern "C" {
  #endif

  #ifndef SDL_CAMERA_PREFIX
    #define SDL_CAMERA_PREFIX(name) name
  #endif

  #ifdef SDL_CAMERA_STATIC
    #define SDL_CAMERA_DEF static inline
  #else
    #define SDL_CAMERA_DEF
  #endif
/**
 * @brief Lightweight 2D camera descriptor.
 *
 * All fields are public for direct tweaking between calls.
 */
using Camera = struct SDL_CAMERA_PREFIX(CameraBackend) {
    float     x;        /**< World-space X of view top-left. */
    float     y;        /**< World-space Y of view top-left. */
    float     zoom;     /**< Zoom factor: 1=1:1, >1 zoom in, <1 zoom out. */
    int       screen_w; /**< Logical screen width in pixels (pre-zoom). */
    int       screen_h; /**< Logical screen height in pixels (pre-zoom). */
    SDL_FRect bounds;   /**< World rect camera is clamped to; w/h==0 disables. */
    float     lerp;     /**< Follow smoothing [0,1]; 1 snap, smaller = smoother. */
};

/*  Public API */
/**
 * @brief Initialize a camera sized to the given logical screen.
 *
 * Sets position (0,0), zoom=1, bounds disabled, lerp=1 (snap).
 *
 * @param cam      Camera to init.
 * @param screen_w Logical render width in pixels.
 * @param screen_h Logical render height in pixels.
 */
SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(Camera_Init)(SDL_CAMERA_PREFIX(Camera) * cam, int screen_w,
                                                   int screen_h);

/**
 * @brief Smoothly re-center the camera on a target world point.
 *
 * Uses the camera's `lerp` to ease toward the desired top-left
 * such that the target appears centered in view, then clamps to bounds.
 *
 * @param cam       Camera.
 * @param target_x  World X you want centered.
 * @param target_y  World Y you want centered.
 */
SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(Camera_Follow)(SDL_CAMERA_PREFIX(Camera) * cam,
                                                     float target_x, float target_y);

/**
 * @brief Apply camera zoom to an SDL_Renderer (no translation).
 *
 * Calls SDL_SetRenderScale(ren, cam->zoom, cam->zoom) and resets viewport
 * to full renderer output. *Translation is not handled*; you must still offset
 * draw calls by cam->x/y (or use Camera_WorldToScreen()).
 *
 * @param cam  Camera.
 * @param ren  SDL_Renderer to configure.
 */
SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(Camera_ApplyToRenderer)(SDL_CAMERA_PREFIX(Camera) * cam,
                                                              SDL_Renderer *ren);

/**
 * @brief Convert a world-space rect to screen-space using the camera.
 *
 * Applies translation relative to cam->x/y and scales by cam->zoom.
 * Useful when you *don't* rely on Camera_ApplyToRenderer() for scaling.
 *
 * @param cam   Camera.
 * @param world World-space rect.
 * @return Screen-space rect to submit to SDL rendering APIs.
 */
SDL_CAMERA_DEF SDL_FRect SDL_CAMERA_PREFIX(Camera_WorldToScreen)(const SDL_CAMERA_PREFIX(Camera) *
                                                                     cam,
                                                                 SDL_FRect world);
  /*  Implementation */
  #if defined(SDL_CAMERA_IMPLEMENTATION) && !defined(SDL_CAMERA_IMPL_GUARD)
    #define SDL_CAMERA_IMPL_GUARD

/* Internal: clamp camera to its bounds (if enabled). */
SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(_clamp)(SDL_CAMERA_PREFIX(Camera) * c) {
  if (c->bounds.w > 0 && c->bounds.h > 0) {
    const float view_w = c->screen_w / c->zoom;
    const float view_h = c->screen_h / c->zoom;
    const float max_x = c->bounds.x + c->bounds.w - view_w;
    const float max_y = c->bounds.y + c->bounds.h - view_h;

    if (c->x < c->bounds.x) {
      c->x = c->bounds.x;
    }
    if (c->y < c->bounds.y) {
      c->y = c->bounds.y;
    }
    if (c->x > max_x) {
      c->x = max_x;
    }
    if (c->y > max_y) {
      c->y = max_y;
    }
  }
}

SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(Camera_Init)(SDL_CAMERA_PREFIX(Camera) * c, int w, int h) {
  *c = {
      .x = 0,
      .y = 0,
      .zoom = 1.f,
      .screen_w = w,
      .screen_h = h,
      .bounds = {0, 0, 0, 0},
      .lerp = 1.f
  };
}

SDL_CAMERA_DEF void SDL_CAMERA_PREFIX(Camera_Follow)(SDL_CAMERA_PREFIX(Camera) * c, float target_x,
                                                     float target_y) {
  const float desired_x = target_x - (c->screen_w / (2.f * c->zoom));
  const float desired_y = target_y - (c->screen_h / (2.f * c->zoom));

  c->x += (desired_x - c->x) * c->lerp;
  c->y += (desired_y - c->y) * c->lerp;

  SDL_CAMERA_PREFIX(_clamp)(c);
}

static inline void Camera_ApplyToRenderer(Camera *c, SDL_Renderer *ren) {
  SDL_SetRenderScale(ren, c->zoom, c->zoom);
  SDL_SetRenderViewport(ren, nullptr);
}

SDL_CAMERA_DEF SDL_FRect SDL_CAMERA_PREFIX(Camera_WorldToScreen)(const SDL_CAMERA_PREFIX(Camera) *
                                                                     c,
                                                                 SDL_FRect w) {
  return {(w.x - c->x) * c->zoom, (w.y - c->y) * c->zoom, w.w * c->zoom, w.h * c->zoom};
}

  #endif
  #ifdef __cplusplus
}
  #endif
#endif