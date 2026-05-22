#pragma once
#include "flint/ui/ui-node.h"

namespace Flint {
  class UISprite : public UINode {
    public:
      UISprite() = delete;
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