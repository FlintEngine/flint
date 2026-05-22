#include "flint/ui/widgets/label.h"

#include "flint/ui/rendering/ui-renderer.h"

namespace Flint {

  UILabel::UILabel(std::string text) {
    setText(std::move(text));
  }

  void UILabel::setText(std::string text) {
    m_text = std::move(text);
  }

  const std::string &UILabel::getText() const {
    return m_text;
  }

  void UILabel::setFontSize(uint16_t fontSize) {
    if (fontSize == 0) {
      return;
    }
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
    float       desiredHeight = scaledFontSize;
    if (constraints.renderer && !m_text.empty()) {
      const auto measured = constraints.renderer->measureText(m_text, scaledFontSize, m_fontName,
                                                              m_fontWeight);
      desiredWidth = measured.x;
      desiredHeight = measured.y;
    }
    m_desiredSize = {desiredWidth, desiredHeight};
  }

  void UILabel::render(UIRenderer &renderer) const {
    if (!m_visible || m_text.empty()) {
      return;
    }
    renderer.drawText(m_text, m_layoutRect.position.x, m_layoutRect.position.y,
                      m_fontSize * m_displayScale, m_color, m_fontName, m_fontWeight);
  }

}
