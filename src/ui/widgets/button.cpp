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

  void UIButton::setFontSize(float size) {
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

  void UIButton::activate() {
    if (m_onClick) {
      m_onClick();
    }
  }

  const Color &UIButton::currentColor() const {
    return (m_hovered || m_focused) ? m_activeColor : m_normalColor;
  }

  void UIButton::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    if (m_desiredSize.x == 0.f && m_desiredSize.y == 0.f) {
      m_desiredSize = {0.f, m_fontSize * m_displayScale};
    }
  }

  void UIButton::arrange(const Rect<float> &rect) {
    m_layoutRect = rect;

    m_layoutRect.position.y = rect.position.y;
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
          if (event.mouseButton == SDL_BUTTON_LEFT && m_hovered) {
            activate();
          }
          break;
        }

      case UIEventType::Submit:
        {
          if (m_focused) {
            activate();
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

    Vec2f textSize = renderer.measureText(m_text, m_fontSize * m_displayScale);

    if (!m_text.empty()) {
      renderer.drawText(m_text, m_layoutRect.position.x, m_layoutRect.position.y + textSize.y,
                        m_fontSize * m_displayScale, currentColor());
    }

    for (const auto &child : m_children) {
      if (child) {
        child->render(renderer);
      }
    }
  }

}
