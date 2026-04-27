#include "flint/ui/widgets/panel.h"

#include "flint/ui/rendering/ui-renderer.h"

#include <algorithm>

namespace Flint {

  void UIPanel::setLayout(UILayoutDirection direction) {
    m_direction = direction;
  }

  void UIPanel::setPadding(UIPadding padding) {
    m_padding = padding;
  }

  void UIPanel::setSpacing(float spacing) {
    m_spacing = spacing;
  }

  void UIPanel::measure(UIConstraints constraints) {
    const float padH = m_padding.left + m_padding.right;
    const float padV = m_padding.top + m_padding.bottom;

    UIConstraints inner = constraints;
    inner.maxSize.x = std::max(0.f, constraints.maxSize.x - padH);
    inner.maxSize.y = std::max(0.f, constraints.maxSize.y - padV);

    for (auto &child : m_children) {
      child->measure(inner);
    }

    if (m_desiredSize.x != 0.f || m_desiredSize.y != 0.f) {
      return;
    }

    const bool vertical = (m_direction == UILayoutDirection::Vertical);
    float      totalMain = 0.f;
    float      maxCross = 0.f;

    for (std::size_t i = 0; i < m_children.size(); ++i) {
      const Vec2f desiredSize = m_children[i]->getDesiredSize();
      if (vertical) {
        totalMain += desiredSize.y;
        maxCross = std::max(maxCross, desiredSize.x);
      } else {
        totalMain += desiredSize.x;
        maxCross = std::max(maxCross, desiredSize.y);
      }
      if (i + 1 < m_children.size()) {
        totalMain += m_spacing;
      }
    }

    if (vertical) {
      m_desiredSize = {maxCross + padH, totalMain + padV};
    } else {
      m_desiredSize = {totalMain + padH, maxCross + padV};
    }
  }

  void UIPanel::arrange(const Rect<float> &rect) {
    m_layoutRect = rect;
    if (m_children.empty()) {
      return;
    }

    const float contentX = rect.position.x + m_padding.left;
    const float contentY = rect.position.y + m_padding.top;
    const float contentW = std::max(0.f, rect.size.x - m_padding.left - m_padding.right);
    const float contentH = std::max(0.f, rect.size.y - m_padding.top - m_padding.bottom);
    const bool  vertical = (m_direction == UILayoutDirection::Vertical);

    float fixedTotal = 0.f;
    int   flexCount = 0;
    for (const auto &child : m_children) {
      const Vec2f ds = child->getDesiredSize();
      const float sz = vertical ? ds.y : ds.x;
      if (sz > 0.f) {
        fixedTotal += sz;
      } else {
        ++flexCount;
      }
    }

    const float totalSpacing = m_spacing * static_cast<float>(
                                               m_children.size() > 1 ? m_children.size() - 1 : 0);
    const float mainSize = vertical ? contentH : contentW;
    const float remaining = mainSize - fixedTotal - totalSpacing;
    const float flexSlot = (flexCount > 0)
                               ? std::max(0.f, remaining / static_cast<float>(flexCount))
                               : 0.f;

    float cursor = vertical ? contentY : contentX;

    for (const auto &child : m_children) {
      const Vec2f desiredSize = child->getDesiredSize();
      const float main = vertical ? desiredSize.y : desiredSize.x;
      const float cross = vertical ? desiredSize.x : desiredSize.y;
      const float slot = (main > 0.f) ? main : flexSlot;

      const float crossSlot = vertical ? (cross > 0.f ? cross : contentW)
                                       : (cross > 0.f ? cross : contentH);

      Rect<float> childRect = vertical
          ? Rect<float>{{contentX, cursor}, {crossSlot, slot}}
      : Rect<float>{{cursor, contentY}, {slot, crossSlot}};

      child->arrange(childRect);
      cursor += slot + m_spacing;
    }
  }

  void UIPanel::render(UIRenderer &renderer) const {
    if (!m_visible) {
      return;
    }
    for (const auto &child : m_children) {
      if (child) {
        child->render(renderer);
      }
    }
  }

}
