#include "flint/ui/widgets/sprite.h"

namespace Flint {
  UISprite::UISprite(GPUTexture &texture)
    : m_texture(&texture) {
  }

  void UISprite::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    m_desiredSize = m_baseSize * m_displayScale;
  }

  void UISprite::render(UIRenderer &renderer) const {
    if (!m_texture || !m_visible) {
      return;
    }
    renderer.drawTexture(*m_texture, m_layoutRect, m_tint);

    for (const auto &child : m_children) {
      if (child) {
        child->render(renderer);
      }
    }
  }
}