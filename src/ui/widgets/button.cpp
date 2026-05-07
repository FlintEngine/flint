#include "flint/ui/widgets/button.h"

#include "flint/ui/rendering/ui-renderer.h"
#include "flint/ui/ui-event.h"

#include <SDL3/SDL_mouse.h>

namespace Flint {

  UIButton::UIButton(std::string text)
    : m_text(std::move(text)) {
  }

  void UIButton::setText(const std::string &text) {
    m_text = text;
  }

  void UIButton::setFontSize(uint16_t size) {
    if (size == 0) {
      return;
    }
    m_fontSize = size;
  }

  void UIButton::setNormalColor(const Color &color) {
    m_normalColor = color;
  }

  void UIButton::setActiveColor(const Color &color) {
    m_activeColor = color;
  }

  void UIButton::setFocused(bool focused) {
    m_focused = focused;
  }

  const std::string &UIButton::getText() const {
    return m_text;
  }

  float UIButton::getFontSize() const {
    return m_fontSize;
  }

  void UIButton::setOnClick(std::function<void()> callback) {
    m_onClick = std::move(callback);
  }

  void UIButton::activate() const {
    if (m_onClick) {
      m_onClick();
    }
  }

  const Color &UIButton::currentColor() const {
    return (m_hovered || m_focused) ? m_activeColor : m_normalColor;
  }

  void UIButton::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    if (m_icon) {
      m_icon->measure(constraints);
    }

    float iconW = m_icon ? m_icon->getDesiredSize().x : 0.f;
    float iconH = m_icon ? m_icon->getDesiredSize().y : 0.f;
    if (m_icon && !m_text.empty()) {
      iconW += m_iconGap;
    }
    float textH = m_fontSize * m_displayScale;
    float textW = 0.f;
    float height = iconH > textH ? iconH : textH;

    if (constraints.renderer && !m_text.empty()) {
      Vec2f measured = constraints.renderer->measureText(m_text, m_fontSize * m_displayScale,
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

  void UIButton::render(UIRenderer &renderer) const {
    if (!m_visible) {
      return;
    }
    if (m_icon) {
      const Color &tint = (m_hovered || m_focused) ? m_activeColor : m_normalColor;
      m_icon->setTint(tint);
      m_icon->render(renderer);
    }
    float textX = m_layoutRect.position.x;
    if (m_icon && m_iconPlacement == IconPlacement::Left) {
      textX += m_icon->getDesiredSize().x + m_iconGap;
    }
    if (!m_text.empty()) {
      Vec2f textSize = renderer.measureText(m_text, m_fontSize * m_displayScale, m_fontName,
                                            m_fontWeight);
      float textY = m_layoutRect.position.y + (m_layoutRect.size.y - textSize.y) * 0.5f;
      renderer.drawText(m_text, textX, textY, m_fontSize * m_displayScale, currentColor(),
                        m_fontName, m_fontWeight);
    }
  }

}
