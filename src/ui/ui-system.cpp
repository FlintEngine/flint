// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/ui-system.h"

#include "flint/core/log.h"
#include "flint/input/event.h"
#include "flint/ui/ui-builder.h"
#include "flint/ui/ui-canvas.h"
#include "flint/ui/ui-parser.h"

#include <cmath>
#include <ranges>

namespace Flint {

  UIContext *UISystem::createContext(std::string name) {
    auto contextPtr = std::make_unique<UIContext>(name);
    auto [it, inserted] = m_contexts.emplace(name, std::move(contextPtr));
    if (!inserted) {
      FLINT_ENGINE_WARN("UISystem::createContext: context '{}' already exists, returning existing",
                        it->first);
    }
    UIContext *context = it->second.get();
    context->setDisplayScale(m_displayScale);
    return context;
  }

  void UISystem::destroyContext(std::string name) {
    auto it = m_contexts.find(name);
    if (it == m_contexts.end()) {
      FLINT_ENGINE_WARN("UISystem::destroyContext: context '{}' not found", name);
      return;
    }
    if (m_activeContext == it->second.get()) {
      m_activeContext = nullptr;
    }
    m_contexts.erase(it);
  }

  UIContext *UISystem::getContext(const std::string &name) const {
    auto it = m_contexts.find(name);
    return (it != m_contexts.end()) ? it->second.get() : nullptr;
  }

  UIContext *UISystem::getActiveContext() const {
    return m_activeContext;
  }

  void UISystem::setDisplayScale(float scale) {
    m_displayScale = scale;
    if (m_activeContext) {
      m_activeContext->setDisplayScale(m_displayScale);
    }
  }

  void UISystem::setActiveContext(const std::string &name) {
    UIContext *ctx = getContext(name);
    if (!ctx) {
      FLINT_ENGINE_ERROR("UISystem::setActiveContext: context '{}' not found", name);
      return;
    }
    m_activeContext = ctx;
    m_activeContext->setDisplayScale(m_displayScale);
    m_axisNavFiredX = false;
    m_axisNavFiredY = false;
  }

  void UISystem::clearActiveContext() {
    m_activeContext = nullptr;
  }

  void UISystem::update(float deltaTime) const {
    if (m_activeContext) {
      m_activeContext->update(deltaTime);
    }
  }

  void UISystem::handleEvent(const AppEvent &appEvent) {
    if (!m_activeContext) {
      return;
    }

    if (appEvent.type == EventType::GamepadAxisMove) {
      const bool isX = (appEvent.gamepadAxis.axis == GamepadAxis::leftX);
      const bool isY = (appEvent.gamepadAxis.axis == GamepadAxis::leftY);

      if (!isX && !isY) {
        return;
      }

      const float v = appEvent.gamepadAxis.value;

      bool &fired = isX ? m_axisNavFiredX : m_axisNavFiredY;

      const bool deflected = std::abs(v) > NAV_FIRE_THRESHOLD;
      const bool neutral = std::abs(v) < NAV_RESET_THRESHOLD;

      if (deflected && !fired) {
        fired = true;
      } else if (neutral) {
        fired = false;
        return;
      } else {
        return;
      }
    }

    UIEvent uiEvent = toUiEvent(appEvent);
    if (uiEvent.type == UIEventType::None) {
      return;
    }

    m_activeContext->handleEvent(uiEvent);
  }

  void UISystem::render(UICanvas &canvas) const {
    if (m_activeContext) {
      m_activeContext->render(canvas);
    }
  }

}
