// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/widgets/label.h"

#include "flint/ui/ui-canvas.h"

namespace Flint {

  UILabel::UILabel(std::string text) {
    setText(std::move(text));
  }

  void UILabel::measure(UIConstraints constraints) {
    UINode::measure(constraints);
    const float scaledFontSize = m_fontSize * m_displayScale;
    float       desiredWidth = 0.f;
    float       desiredHeight = scaledFontSize;
    if (constraints.canvas && !m_text.empty()) {
      const auto measured = constraints.canvas->measureText(m_text, scaledFontSize, m_fontName,
                                                            m_fontWeight);
      desiredWidth = measured.x;
      desiredHeight = measured.y;
    }
    m_desiredSize = {desiredWidth, desiredHeight};
  }

  void UILabel::arrange(const Rect<float> &rect) {
    UINode::arrange(rect);
    m_layoutRect = {
        {rect.position.x + m_localPosition.x, rect.position.y + m_localPosition.y},
        rect.size
    };
  }

  void UILabel::render(UICanvas &canvas) const {
    if (!m_visible || m_text.empty()) {
      return;
    }
    if (!m_text.empty()) {
      const float scaledFontSize = m_fontSize * m_displayScale;

      const float glyphOffset = canvas.getGlyphCenterOffset(m_text, scaledFontSize, m_fontName,
                                                            m_fontWeight);
      const float boxCenter = m_layoutRect.position.y + m_layoutRect.size.y * 0.5f;

      const float opticalShift = m_textOpticalBias * scaledFontSize;
      canvas.drawText(m_text, m_layoutRect.position.x, boxCenter - glyphOffset - opticalShift,
                      scaledFontSize, m_normalColor, m_fontName, m_fontWeight);
    }

    UINode::render(canvas);
  }

}
