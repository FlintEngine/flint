// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/ui-context.h"

#include "flint/ui/ui-canvas.h"
#include "flint/ui/ui-event.h"
#include "flint/ui/ui-node.h"
#include "flint/ui/widgets/button.h"

#include <spdlog/spdlog.h>

#include <algorithm>

namespace Flint {

  UIContext::UIContext(std::string name)
    : m_name(std::move(name)) {
  }

  UIContext::~UIContext() = default;

  const std::string &UIContext::getName() const {
    return m_name;
  }

  void UIContext::setRoot(std::unique_ptr<UINode> root) {
    m_root = std::move(root);
    m_hoveredNode = nullptr;
    m_focusedNode = nullptr;

    if (m_root) {
      m_root->setContext(this);
    }
  }

  UINode *UIContext::getRoot() const {
    return m_root.get();
  }

  UINode *UIContext::getFocusedNode() const {
    return m_focusedNode;
  }

  UINode *UIContext::getHoveredNode() const {
    return m_hoveredNode;
  }

  UIInputMode UIContext::getInputMode() const {
    return m_inputMode;
  }

  void UIContext::setFocusedNode(UINode *node) {
    if (auto *prev = m_focusedNode) {
      prev->setFocused(false);
    }
    m_focusedNode = node;
    if (auto *next = m_focusedNode) {
      next->setFocused(true);
    }
  }

  void UIContext::setInputMode(UIInputMode mode) {
    if (m_inputMode == mode) {
      return;
    }
    m_inputMode = mode;
  }

  void UIContext::clearFocus() {
    setFocusedNode(nullptr);
  }

  void UIContext::update(float /*deltaTime*/) {
  }

  static void collectFocusable(UINode *node, std::vector<UINode *> &out) {
    if (!node || !node->isVisible() || !node->isEnabled()) {
      return;
    }
    if (node->isFocusable()) {
      out.push_back(node);
    }
    for (const auto &child : node->getChildren()) {
      collectFocusable(child.get(), out);
    }
  }

  UINode *UIContext::findHitNode(UINode *node, Vec2f point) {
    if (!node || !node->isVisible() || !node->isEnabled()) {
      return nullptr;
    }
    if (!node->hitTest(point)) {
      return nullptr;
    }
    const auto &children = node->getChildren();
    for (auto it = children.rbegin(); it != children.rend(); ++it) {
      if (UINode *hit = findHitNode(it->get(), point)) {
        return hit;
      }
    }
    return node;
  }

  void UIContext::handleEvent(const UIEvent &event) {
    if (!m_root) {
      return;
    }

    const UIInputMode previousMode = m_inputMode;

    switch (event.source) {
      case UIInputSource::Mouse:
        setInputMode(UIInputMode::Mouse);
        break;
      case UIInputSource::Keyboard:
        setInputMode(UIInputMode::Keyboard);
        break;
      case UIInputSource::Gamepad:
        setInputMode(UIInputMode::Gamepad);
        break;
      default:
        break;
    }

    switch (event.type) {
      case UIEventType::MouseMove:
        {
          if (previousMode != UIInputMode::Mouse) {
            clearFocus();
          }
          m_hoveredNode = findHitNode(m_root.get(), event.mousePosition);
          m_root->handleEvent(event);
          break;
        }

      case UIEventType::MouseButtonDown:
      case UIEventType::MouseButtonUp:
        {
          m_root->handleEvent(event);
          break;
        }

      case UIEventType::NavigateUp:
        {
          std::vector<UINode *> focusable;
          collectFocusable(m_root.get(), focusable);
          if (focusable.empty()) {
            break;
          }

          UINode *start = getNavigationStartNode(focusable);
          if (!start) {
            setFocusedNode(focusable.back());
          } else {
            auto it = std::find(focusable.begin(), focusable.end(), start);
            if (it == focusable.end() || it == focusable.begin()) {
              setFocusedNode(focusable.back());
            } else {
              setFocusedNode(*std::prev(it));
            }
          }
          break;
        }

      case UIEventType::NavigateDown:
        {
          std::vector<UINode *> focusable;
          collectFocusable(m_root.get(), focusable);
          if (focusable.empty()) {
            break;
          }

          UINode *start = getNavigationStartNode(focusable);
          if (!start) {
            setFocusedNode(focusable.front());
          } else {
            auto it = std::find(focusable.begin(), focusable.end(), start);
            if (it == focusable.end()) {
              setFocusedNode(focusable.front());
            } else {
              ++it;
              setFocusedNode(it == focusable.end() ? focusable.front() : *it);
            }
          }
          break;
        }

      case UIEventType::NavigateLeft:
        {
          if (m_focusedNode && m_focusedNode->consumesDirectionalInput()) {
            m_focusedNode->handleEvent(event);
            break;
          }
          std::vector<UINode *> focusable;
          collectFocusable(m_root.get(), focusable);
          if (focusable.empty()) {
            break;
          }

          UINode *start = getNavigationStartNode(focusable);
          if (!start) {
            setFocusedNode(focusable.back());
          } else {
            auto it = std::find(focusable.begin(), focusable.end(), start);
            if (it == focusable.end() || it == focusable.begin()) {
              setFocusedNode(focusable.back());
            } else {
              setFocusedNode(*std::prev(it));
            }
          }
          break;
        }

      case UIEventType::NavigateRight:
        {
          if (m_focusedNode && m_focusedNode->consumesDirectionalInput()) {
            m_focusedNode->handleEvent(event);
            break;
          }
          std::vector<UINode *> focusable;
          collectFocusable(m_root.get(), focusable);
          if (focusable.empty()) {
            break;
          }

          UINode *start = getNavigationStartNode(focusable);
          if (!start) {
            setFocusedNode(focusable.front());
          } else {
            auto it = std::find(focusable.begin(), focusable.end(), start);
            if (it == focusable.end()) {
              setFocusedNode(focusable.front());
            } else {
              ++it;
              setFocusedNode(it == focusable.end() ? focusable.front() : *it);
            }
          }
          break;
        }

      case UIEventType::Submit:
        {
          if (m_focusedNode) {
            m_focusedNode->handleEvent(event);
          }
          break;
        }

      case UIEventType::Cancel:
        {
          clearFocus();
          m_root->handleEvent(event);
          break;
        }

      case UIEventType::KeyDown:
      case UIEventType::KeyUp:
        {
          m_root->handleEvent(event);
          break;
        }

      default:
        break;
    }
  }

  void UIContext::render(UICanvas &canvas) const {
    if (!m_root) {
      return;
    }

    const Vec2f screenSize = canvas.getScreenSize();
    if (screenSize != m_lastLayoutSize) {
      m_layoutDirty = true;
      m_lastLayoutSize = screenSize;
    }

    if (m_layoutDirty) {
      const Rect<float> screen{
          {0.f, 0.f},
          {screenSize}
      };
      const UIConstraints constraints{
          {0.f, 0.f},
          screenSize, m_displayScale, &canvas
      };
      m_root->measure(constraints);
      m_root->arrange(screen);
      m_layoutDirty = false;
    }

    m_root->render(canvas);
  }

  UINode *UIContext::findById(const std::string &id) const {
    return findByIdRecursive(m_root.get(), id);
  }

  UINode *UIContext::findByIdRecursive(UINode *node, const std::string &id) const {
    if (!node) {
      return nullptr;
    }
    if (node->getId() == id) {
      return node;
    }
    for (const auto &child : node->getChildren()) {
      if (UINode *found = findByIdRecursive(child.get(), id)) {
        return found;
      }
    }
    return nullptr;
  }

  UINode *UIContext::getNavigationStartNode(const std::vector<UINode *> &focusable) const {
    if (m_focusedNode) {
      return m_focusedNode;
    }

    if (m_hoveredNode) {
      auto it = std::find(focusable.begin(), focusable.end(), m_hoveredNode);
      if (it != focusable.end()) {
        return m_hoveredNode;
      }
    }

    return nullptr;
  }
}
