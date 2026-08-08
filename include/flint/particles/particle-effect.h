// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/camera/camera.h"
#include "flint/math/types.h"

namespace Flint {
  class GPURenderer;

  /**
   * @brief Abstract interface for a self-contained particle effect.
   *
   * Implementations manage their own simulation state and GPU resources.
   * The owner calls update() each frame followed by render() to display the effect.
   * isFinished() can be polled to determine when the effect can be destroyed.
   */
  class ParticleEffect {
    public:
      virtual ~ParticleEffect() = default;
      /**
       * @brief Advance the particle simulation by @p dt seconds.
       *
       * @param dt Delta time since the last frame, in seconds.
       */
      virtual void update(float dt) = 0;
      /**
       * @brief Submit particle draw calls to the renderer.
       *
       * @param renderer   GPU renderer that will execute the draw commands.
       * @param cam        Camera used to transform particles to screen space.
       * @param screenSize Logical render-target size in pixels.
       */
      virtual void render(GPURenderer &renderer, const Camera &cam, const Vec2i &screenSize) = 0;
      /** @brief Return true when the effect has emitted and faded all particles.
       *
       * Once this returns true the owner may safely destroy this object.
       */
      virtual bool isFinished() const = 0;
  };
}