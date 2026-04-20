#pragma once
#include "flint/ui/ui-node.h"

namespace Flint {
  class UISprite : public UINode {
    public:
      UISprite() = delete;
      explicit UISprite(GPUTexture &texture);

      void measure(UIConstraints constraints) override;

      ~UISprite() override = default;

      void render(UIRenderer &renderer) const override;

      void setTint(const Color &color) {
        m_tint = color;
      }

    private:
      GPUTexture *m_texture = nullptr;
      float       m_scale = 16.f;
      Color       m_tint = {255, 255, 255, 255};
  };

}