// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/widgets/sprite.h"

#include "flint/ui/ui-canvas.h"

namespace Flint {
  UISprite::UISprite(GPUTexture &texture) {
    setTexture(texture);
  }

  void UISprite::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    m_desiredSize = m_baseSize * m_displayScale;
  }

  void UISprite::arrange(const Rect<float> &rect) {
    Vec2f size = {
        m_baseSize.x > 0.f ? m_baseSize.x * m_displayScale : rect.size.x,
        m_baseSize.y > 0.f ? m_baseSize.y * m_displayScale : rect.size.y,
    };

    m_layoutRect = {
        {rect.position.x + m_localPosition.x, rect.position.y + m_localPosition.y},
        size,
    };
  }

  void UISprite::setTexture(GPUTexture &texture) {
    m_texture = &texture;
    m_baseSize = {static_cast<float>(texture.getWidth()), static_cast<float>(texture.getHeight())};
  }

  void UISprite::render(UICanvas &canvas) const {
    if (!m_texture || !m_visible) {
      return;
    }
    canvas.drawTexture(*m_texture, m_layoutRect, m_normalColor);

    UINode::render(canvas);
  }
}