// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/widgets/button.h"

#include "flint/ui/ui-canvas.h"
#include "flint/ui/ui-event.h"

#include <SDL3/SDL_mouse.h>

namespace Flint {
  UIButton::UIButton() {
    setHorizontalAlign(UIAlign::Start);
  }

  UIButton::UIButton(std::string text)
    : UIButton() {
    setText(std::move(text));
  }

  void UIButton::setOnClick(std::function<void()> callback) {
    m_onClick = std::move(callback);
  }

  void UIButton::activate() const {
    if (m_onClick) {
      m_onClick();
    }
  }

  void UIButton::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    if (m_icon) {
      m_icon->measure(constraints);
    }

    float iconW = m_icon ? m_icon->getDesiredSize().x : 0.f;
    float iconH = m_icon ? m_icon->getDesiredSize().y : 0.f;
    if (m_icon && !m_text.empty()) {
      iconW += m_iconGap * m_displayScale;
    }
    float textH = m_fontSize * m_displayScale;
    float textW = 0.f;
    float height = iconH > textH ? iconH : textH;

    if (constraints.canvas && !m_text.empty()) {
      Vec2f measured = constraints.canvas->measureText(m_text, m_fontSize * m_displayScale,
                                                       m_fontName, m_fontWeight);
      textW = measured.x;
      textH = measured.y;
      height = iconH > textH ? iconH : textH;
    }

    m_desiredSize = {iconW + textW, height};
  }

  void UIButton::arrange(const Rect<float> &rect) {
    UINode::arrange(rect);

    if (!m_icon) {
      return;
    }

    Vec2f iconSize = m_icon->getDesiredSize();
    float x = (m_iconPlacement == IconPlacement::Left)
                  ? m_layoutRect.position.x
                  : m_layoutRect.position.x + m_layoutRect.size.x - iconSize.x;

    float y = m_layoutRect.position.y + (m_layoutRect.size.y - iconSize.y) * 0.5f;

    m_icon->arrange({
        {x, y},
        iconSize
    });
  }

  void UIButton::handleEvent(const UIEvent &event) {
    if (!m_visible || !m_enabled) {
      return;
    }

    switch (event.type) {
      case UIEventType::MouseMove:
        {
          m_hovered = hitTest(event.mousePosition);
          break;
        }

      case UIEventType::MouseButtonDown:
        {
          if (event.mouseButton == SDL_BUTTON_LEFT && hitTest(event.mousePosition)) {
            activate();
            return;
          }
          break;
        }

      case UIEventType::Submit:
        {
          if (m_focused) {
            activate();
            return;
          }
          break;
        }

      default:
        {
          break;
        }
    }

    for (auto &child : m_children) {
      child->handleEvent(event);
    }
  }

  void UIButton::render(UICanvas &canvas) const {
    if (!m_visible) {
      return;
    }
    if (m_icon) {
      m_icon->setColor(currentColor());
      m_icon->render(canvas);
    }
    float textX = m_layoutRect.position.x;
    if (m_icon && m_iconPlacement == IconPlacement::Left) {
      textX += m_icon->getDesiredSize().x + m_iconGap * m_displayScale;
    }
    if (!m_text.empty()) {
      const float scaledFontSize = m_fontSize * m_displayScale;
      const float glyphOffset = canvas.getGlyphCenterOffset(m_text, scaledFontSize, m_fontName,
                                                            m_fontWeight);
      const float boxCenter = m_layoutRect.position.y + m_layoutRect.size.y * 0.5f;

      const float opticalShift = m_textOpticalBias * scaledFontSize;
      float       textY = boxCenter - glyphOffset - opticalShift;

      canvas.drawText(m_text, textX, textY, scaledFontSize, currentColor(), m_fontName,
                      m_fontWeight);
    }

    UINode::render(canvas);
  }

}
