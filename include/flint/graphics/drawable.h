// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/graphics/gpu/gpu-texture.h"

#include <memory>

namespace Flint {
  class RenderQueue;
  class GPURenderer;

  /**
   * @brief Interface for objects that contribute ordered work to a rendered frame.
   *
   * Concrete drawables implement emit() to describe their geometry or custom
   * rendering through RenderQueue.
   *
   * @see RenderQueue
   */
  class Drawable {
    public:
      virtual ~Drawable() = default;

      /**
       * @brief Emit this drawable's rendering work for the current frame.
       *
       * Called once after submitted drawables have been sorted by DrawLayer.
       * Implementations must enqueue work through @p queue rather than issuing
       * immediate GPU commands.
       *
       * @param queue Queue receiving this drawable's rendering work.
       */
      virtual void emit(RenderQueue &queue) const = 0;

      /**
       * @brief Associate a texture with this drawable.
       *
       * @param texture Non-owning pointer. It must remain valid while the
       *                drawable may be submitted.
       */
      void setGPUTexture(GPUTexture *texture) {
        m_gpuTexture = texture;
      }

      /**
       * @brief Get the associated GPU texture.
       *
       * @return GPUTexture* Non-owning pointer to the GPU texture, or nullptr if unbound.
       */
      [[nodiscard]] GPUTexture *getGPUTexture() const {
        return m_gpuTexture;
      }

    protected:
      GPUTexture *m_gpuTexture = nullptr;  ///< Non-owning reference to the GPU texture asset.
  };

  /**
   * @brief Controls the broad ordering of submitted drawables.
   *
   * Lower-valued layers are rendered first.
   */
  enum class DrawLayer {
    Background = 0, /**< Furthest layer; drawn first. */
    Midground = 1,  /**< Main game-world layer. */
    Foreground = 2, /**< In-world foreground elements. */
    UI = 3          /**< Nearest layer; drawn last (on top of everything). */
  };

  /** @brief Associates a submitted drawable with its render layer. */
  struct DrawCommand {
      DrawLayer                       layer;    /**< Target rendering pass layer. */
      std::shared_ptr<const Drawable> drawable; /**< Immutable reference to the target drawable. */
  };
}