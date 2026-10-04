// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/ui-node.h"

#include "flint/core/log.h"
#include "flint/graphics/types/color.h"
#include "flint/ui/ui-context.h"

#include <algorithm>

namespace Flint {

  void UINode::setContext(UIContext *context) {
    m_context = context;

    if (m_context && !m_id.empty()) {
      if (idExists(m_id)) {
        FLINT_ENGINE_ERROR("UI Tree Collision: Duplicate ID '{}' found during context ({}) mount. "
                           "Clearing duplicate ID.",
                           m_id, m_context->getName());
        m_id = "";
      }
    }

    for (auto &child : m_children) {
      if (child) {
        child->setContext(context);
      }
    }
  }

  void UINode::addChild(std::unique_ptr<UINode> child) {
    if (!child) {
      return;
    }
    child->m_parent = this;
    m_children.push_back(std::move(child));
    if (m_context) {
      m_children.back()->setContext(m_context);
    }
  }

  void UINode::setPosition(Vec2f position) {
    m_localPosition = position;
  }

  void UINode::setSize(Vec2f size) {
    m_baseSize = size;
  }

  void UINode::setVisible(bool visible) {
    m_visible = visible;
  }

  void UINode::setEnabled(bool enabled) {
    m_enabled = enabled;
  }

  void UINode::setID(std::string id) {
    if (idExists(id)) {
      FLINT_ENGINE_WARN("UI Assignment Rejected: ID '{}' already exists in this context ({}).", id,
                        m_context->getName());
      return;
    }
    m_id = std::move(id);
  }

  const Rect<float> &UINode::getLayoutRect() const {
    return m_layoutRect;
  }

  const std::string &UINode::getId() const {
    return m_id;
  }

  void UINode::setText(std::string text) {
    m_text = std::move(text);
  }

  const std::string &UINode::getText() const {
    return m_text;
  }

  void UINode::setFontSize(uint16_t fontSize) {
    if (fontSize == 0) {
      return;
    }
    m_fontSize = fontSize;
  }

  uint16_t UINode::getFontSize() const {
    return m_fontSize;
  }

  void UINode::setColor(Color color) {
    m_normalColor = color;
  }

  Color UINode::getColor() const {
    return m_normalColor;
  }

  void UINode::measure(UIConstraints constraints) {
    m_displayScale = constraints.scale;
    for (auto &child : m_children) {
      if (child) {
        child->measure(constraints);
      }
    }
  }

  void UINode::arrange(const Rect<float> &rect) {
    Rect<float> arrangeRect(
        {rect.position.x + m_localPosition.x, rect.position.y + m_localPosition.y},
        {m_baseSize.x > 0.f ? m_baseSize.x : rect.size.x,
         m_baseSize.y > 0.f ? m_baseSize.y : rect.size.y});

    m_layoutRect = arrangeRect;
    for (auto &child : m_children) {
      child->arrange(arrangeRect);
    }
  }

  void UINode::handleEvent(const UIEvent &event) {
    if (!m_visible || !m_enabled) {
      return;
    }

    for (auto &child : m_children) {
      if (!child || !child->isVisible() || !child->isEnabled()) {
        continue;
      }

      child->handleEvent(event);
    }
  }

  void UINode::render(UICanvas &canvas) const {
    if (!m_visible) {
      return;
    }
    for (const auto &child : m_children) {
      if (child) {
        child->render(canvas);
      }
    }
  }

  bool UINode::hitTest(Vec2f point) const {
    return m_layoutRect.contains(point);
  }

  void UINode::setHorizontalAlign(UIAlign align) {
    m_horizontalAlign = align;
  }

  void UINode::setVerticalAlign(UIAlign align) {
    m_verticalAlign = align;
  }

  UIAlign UINode::getHorizontalAlign() const {
    return m_horizontalAlign;
  }

  UIAlign UINode::getVerticalAlign() const {
    return m_verticalAlign;
  }

  void UINode::setLayoutGrow(float grow) {
    m_layoutGrow = std::max(0.f, grow);
  }

  float UINode::getLayoutGrow() const {
    return m_layoutGrow;
  }

  bool UINode::idExists(const std::string &id) const {
    if (!m_context) {
      return false;
    }

    UINode *found = m_context->findById(id);

    return found != nullptr && found != this;
  }
}
