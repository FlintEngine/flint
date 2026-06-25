#include "flint/ui/widgets/label.h"

#include "flint/ui/rendering/ui-renderer.h"

namespace Flint {

  UILabel::UILabel(std::string text) {
    setText(std::move(text));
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

  void UILabel::arrange(const Rect<float> &rect) {
    m_layoutRect = {
      {rect.position.x + m_localPosition.x, rect.position.y + m_localPosition.y},
      rect.size
    };
  }

  void UILabel::render(UIRenderer &renderer) const {
    if (!m_visible || m_text.empty()) {
      return;
    }
    const float scaledFontSize = m_fontSize * m_displayScale;

    const float glyphOffset = renderer.getGlyphCenterOffset(m_text, scaledFontSize, m_fontName,
                                                            m_fontWeight);
    const float boxCenter = m_layoutRect.position.y + m_layoutRect.size.y * 0.5f;

    const float opticalShift = m_textOpticalBias * scaledFontSize;
    renderer.drawText(m_text, m_layoutRect.position.x, boxCenter - glyphOffset - opticalShift,
                      scaledFontSize, m_normalColor, m_fontName, m_fontWeight);
  }

}
