#include "flint/ui/widgets/label.h"

#include "flint/ui/rendering/ui-renderer.h"

namespace Flint {

  UILabel::UILabel(std::string text)
    : m_text(std::move(text)) {
  }

  void UILabel::setText(std::string text) {
    m_text = std::move(text);
  }

  const std::string &UILabel::getText() const {
    return m_text;
  }

  void UILabel::setFontSize(float fontSize) {
    m_fontSize = fontSize;
  }

  float UILabel::getFontSize() const {
    return m_fontSize;
  }

  void UILabel::setColor(const Color &color) {
    m_color = color;
  }

  const Color &UILabel::getColor() const {
    return m_color;
  }

  void UILabel::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    const float scaledFontSize = m_fontSize * m_displayScale;
    float       desiredWidth = 0.f;
    if (constraints.measureText && !m_text.empty()) {
      desiredWidth = constraints.measureText(m_text, scaledFontSize).x;
    }
    m_desiredSize = {desiredWidth, scaledFontSize};
  }

  void UILabel::render(UIRenderer &renderer) const {
    if (!m_visible || m_text.empty()) {
      return;
    }

    renderer.drawText(m_text, m_layoutRect.position.x, m_layoutRect.position.y,
                      m_fontSize * m_displayScale, m_color);
    for (const auto &child : m_children) {
      if (child) {
        child->render(renderer);
      }
    }
  }

}
