#pragma once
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
      UISprite() = delete;
      /** @brief Hooks the sprite wrapper directly to a non-owning raw handle texture resource
       * asset. */
      explicit UISprite(GPUTexture &texture);
      ~UISprite() override = default;

      void measure(UIConstraints constraints) override;
      void arrange(const Rect<float> &rect) override;

      void render(UIRenderer &renderer) const override;

      void setTint(Color color) {
        m_tint = color;
      }

    private:
      GPUTexture *m_texture = nullptr;
      Color       m_tint = {255, 255, 255, 255};
  };

}