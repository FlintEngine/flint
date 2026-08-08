// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/widgets/panel.h"

#include "flint/ui/ui-canvas.h"

#include <algorithm>
#include <cmath>

namespace Flint {
  namespace {
    float alignedOffset(float available, float desired, UIAlign align) {
      switch (align) {
        case UIAlign::Center:
          return (available - desired) * 0.5f;

        case UIAlign::End:
          return available - desired;

        case UIAlign::Start:
        case UIAlign::Stretch:
        default:
          return 0.f;
      }
    }

    float alignedSize(float available, float desired, UIAlign align) {
      if (align == UIAlign::Stretch) {
        return available;
      }

      return std::min(desired, available);
    }
  }

  void UIPanel::setLayout(UILayoutDirection direction) {
    m_direction = direction;
  }

  void UIPanel::setPadding(UIPadding padding) {
    m_padding = padding;
  }

  void UIPanel::setGap(float gap) {
    m_gap = gap;
  }

  void UIPanel::measure(UIConstraints constraints) {
    const float padH = m_padding.left + m_padding.right;
    const float padV = m_padding.top + m_padding.bottom;

    UIConstraints inner = constraints;
    inner.maxSize.x = std::max(0.f, constraints.maxSize.x - padH);
    inner.maxSize.y = std::max(0.f, constraints.maxSize.y - padV);

    const bool  vertical = (m_direction == UILayoutDirection::Vertical);
    const bool  horizontal = (m_direction == UILayoutDirection::Horizontal);
    float       totalMain = 0.f;
    float       maxCross = 0.f;
    std::size_t visibleCount = 0;

    for (auto &child : m_children) {
      if (!child || !child->isVisible()) {
        continue;
      }
      UIConstraints childConstraints = inner;
      const float   reservedSpacing = m_gap * static_cast<float>(visibleCount);

      if (vertical) {
        childConstraints.maxSize.y = std::max(0.f, inner.maxSize.y - totalMain - reservedSpacing);
      } else if (horizontal) {
        childConstraints.maxSize.x = std::max(0.f, inner.maxSize.x - totalMain - reservedSpacing);
      }

      child->measure(childConstraints);
      const Vec2f desiredSize = child->getDesiredSize();

      if (vertical) {
        totalMain += desiredSize.y;
        maxCross = std::max(maxCross, desiredSize.x);
      } else if (horizontal) {
        totalMain += desiredSize.x;
        maxCross = std::max(maxCross, desiredSize.y);
      } else {
        maxCross = std::max(maxCross, desiredSize.x);
        totalMain = std::max(totalMain, desiredSize.y);
      }
      ++visibleCount;
    }

    if (visibleCount > 1 && m_direction != UILayoutDirection::None) {
      totalMain += m_gap * static_cast<float>(visibleCount - 1);
    }

    if (vertical) {
      m_desiredSize = {maxCross + padH, totalMain + padV};
    } else if (horizontal) {
      m_desiredSize = {totalMain + padH, maxCross + padV};
    } else {
      m_desiredSize = {maxCross + padH, totalMain + padV};
    }
  }

  void UIPanel::arrange(const Rect<float> &rect) {
    Rect<float> arrangedRect{
        {            rect.position.x + m_localPosition.x,rect.position.y + m_localPosition.y                    },
        {m_baseSize.x > 0.f ? m_baseSize.x : rect.size.x,
         m_baseSize.y > 0.f ? m_baseSize.y : rect.size.y}
    };

    m_layoutRect = arrangedRect;
    if (m_children.empty()) {
      return;
    }

    const float contentX = arrangedRect.position.x + m_padding.left;
    const float contentY = arrangedRect.position.y + m_padding.top;
    const float contentW = std::max(0.f, arrangedRect.size.x - m_padding.left - m_padding.right);
    const float contentH = std::max(0.f, arrangedRect.size.y - m_padding.top - m_padding.bottom);

    if (m_direction == UILayoutDirection::None) {
      for (const auto &child : m_children) {
        if (!child || !child->isVisible()) {
          continue;
        }

        const Vec2f desiredSize = child->getDesiredSize();

        const UIAlign horizontalAlign = child->getHorizontalAlign();
        const UIAlign verticalAlign = child->getVerticalAlign();

        const float width = horizontalAlign == UIAlign::Stretch ? contentW
                                                                : std::min(desiredSize.x, contentW);
        const float height = verticalAlign == UIAlign::Stretch ? contentH
                                                               : std::min(desiredSize.y, contentH);

        float x = contentX;
        float y = contentY;

        if (horizontalAlign == UIAlign::Center) {
          x += (contentW - width) * 0.5f;
        } else if (horizontalAlign == UIAlign::End) {
          x += contentW - width;
        }

        if (verticalAlign == UIAlign::Center) {
          y += (contentH - height) * 0.5f;
        } else if (verticalAlign == UIAlign::End) {
          y += contentH - height;
        }

        child->arrange({
            {    std::floor(x),      std::floor(y)},
            {std::floor(width), std::floor(height)}
        });
      }
      return;
    }

    const bool vertical = m_direction == UILayoutDirection::Vertical;

    float       fixedTotal = 0.f;
    float       growTotal = 0.f;
    std::size_t visibleCount = 0;

    for (const auto &child : m_children) {
      if (!child || !child->isVisible()) {
        continue;
      }

      const Vec2f ds = child->getDesiredSize();
      const float mainSize = vertical ? ds.y : ds.x;
      const float grow = child->getLayoutGrow();

      if (grow > 0.f) {
        growTotal += grow;
      } else {
        fixedTotal += mainSize;
      }
      ++visibleCount;
    }

    const float totalSpacing = m_gap * static_cast<float>(visibleCount > 1 ? visibleCount - 1 : 0);

    const float mainSize = vertical ? contentH : contentW;
    const float remaining = mainSize - fixedTotal - totalSpacing;
    const float growUnit = growTotal > 0.f ? std::max(0.f, remaining / growTotal) : 0.f;

    float cursor = vertical ? contentY : contentX;

    for (const auto &child : m_children) {
      if (!child || !child->isVisible()) {
        continue;
      }

      const Vec2f desiredSize = child->getDesiredSize();
      const float main = vertical ? desiredSize.y : desiredSize.x;
      const float cross = vertical ? desiredSize.x : desiredSize.y;
      const float grow = child->getLayoutGrow();

      const float   slot = grow > 0.f ? growUnit * grow : main;
      const UIAlign crossAlign = vertical ? child->getHorizontalAlign() : child->getVerticalAlign();

      const float availableCross = vertical ? contentW : contentH;

      const float desiredCross = cross > 0.f ? cross : availableCross;
      const float finalCross = alignedSize(availableCross, desiredCross, crossAlign);
      const float crossOffset = alignedOffset(availableCross, finalCross, crossAlign);

      Rect<float> childRect = vertical
        ? Rect<float>{
              { std::floor(contentX + crossOffset), std::floor(cursor) },
              { std::floor(finalCross),             std::floor(slot) }
          }
        : Rect<float>{
              { std::floor(cursor),                 std::floor(contentY + crossOffset) },
              { std::floor(slot),                   std::floor(finalCross) }
          };

      child->arrange(childRect);
      cursor += slot + m_gap;
    }
  }

  void UIPanel::render(UICanvas &canvas) const {
    if (!m_visible) {
      return;
    }
    for (const auto &child : m_children) {
      if (child) {
        child->render(canvas);
      }
    }
  }
}