#pragma once

#include "flint/ui/ui-context.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace Flint {

  class UIRenderer;

  class UISystem {
    public:
      UISystem() = default;
      ~UISystem() = default;

      UISystem(const UISystem &) = delete;
      UISystem &operator=(const UISystem &) = delete;
      UISystem(UISystem &&) = delete;
      UISystem &operator=(UISystem &&) = delete;

      /** @brief Create and register a context. Returns a non-owning pointer. */
      UIContext *createContext(const std::string &name);

      /** @brief Destroy the named context and release its resources. */
      void destroyContext(const std::string &name);

      /** @brief Return an existing context by name, or nullptr if not found. */
      [[nodiscard]] UIContext *getContext(const std::string &name) const;

      /** @brief Return the currently active context, or nullptr. */
      [[nodiscard]] UIContext *getActiveContext() const;

      [[nodiscard]] float getDisplayScale() const {
        return m_displayScale;
      }

      void setActiveContext(const std::string &name);
      void setDisplayScaleAll(float scale);
      void clearActiveContext();

      void update(float deltaTime) const;

      /**
       * @brief Translate an AppEvent to a UIEvent and forward to the active context.
       *
       * Axis hysteresis is applied here: NavigateUp/Down/Left/Right from a
       * gamepad axis are forwarded only once per deflection.  Mouse and button
       * events are always forwarded.
       */
      void handleEvent(const AppEvent &event);

      /**
       * @brief Render the active context.
       *
       * Called by Application::run() while the render pass is active, before
       * the renderer uploads geometry and flushes draw calls.
       */
      void render(UIRenderer &renderer) const;

    private:
      std::unordered_map<std::string, std::unique_ptr<UIContext>> m_contexts;
      UIContext                                                  *m_activeContext = nullptr;

      bool m_axisNavFiredX = false;
      bool m_axisNavFiredY = false;

      static constexpr float NAV_FIRE_THRESHOLD = 50.f;
      static constexpr float NAV_RESET_THRESHOLD = 20.f;

      float m_displayScale = 1.0f;
  };

}
