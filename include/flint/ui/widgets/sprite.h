// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/ui/ui-node.h"

namespace Flint {

  /**
   * @class UISprite
   * @brief A static texture rendering frame component wrapper.
   * * Wraps around a backend GPUTexture allocation reference. Upon instantiation,
   * it extracts width and height metrics from the textures to establish its base layout sizing
   * bounds.
   */
  class UISprite : public UINode {
    public:
      UISprite() = default;

      /** @brief Hooks the sprite wrapper directly to a non-owning raw handle texture resource
       * asset. */
      FLINT_API explicit UISprite(GPUTexture &texture);
      ~UISprite() override = default;

      FLINT_API void setTexture(GPUTexture &texture);

      FLINT_API void measure(UIConstraints constraints) override;
      FLINT_API void arrange(const Rect<float> &rect) override;
      FLINT_API void render(UICanvas &canvas) const override;

    private:
      GPUTexture *m_texture = nullptr;
  };

}
