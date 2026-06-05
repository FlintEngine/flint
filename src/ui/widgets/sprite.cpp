#include "flint/ui/widgets/sprite.h"

namespace Flint {
  UISprite::UISprite(GPUTexture &texture) {
    setTexture(texture);
  }

  void UISprite::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    m_desiredSize = m_baseSize * m_displayScale;
  }

  void UISprite::arrange(const Rect<float> &rect) {
    m_layoutRect = {
      {rect.position.x + m_localPosition.x, rect.position.y + m_localPosition.y},
      rect.size
    };
  }

  void UISprite::setTexture(GPUTexture &texture) {
    m_texture = &texture;
    m_baseSize = {static_cast<float>(texture.getWidth()), static_cast<float>(texture.getHeight())};
  }

  void UISprite::render(UIRenderer &renderer) const {
    if (!m_texture || !m_visible) {
      return;
    }
    renderer.drawTexture(*m_texture, m_layoutRect, m_normalColor);

    UINode::render(renderer);
  }
}