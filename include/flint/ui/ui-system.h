// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/ui/ui-context.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace Flint {

  class UICanvas;

  /**
   * @class UISystem
   * @brief Central gateway subsystem managing UI multi-context lifetimes, resolution scaling, and
   * input filtering.
   *
   * Owned by the main Application layer, Acts as a central router that hosts named
   * user interface trees, scales layout constraints for DPI adjustments, and applies high-speed
   * axis hysteresis to normalize analog hardware inputs into structured UI navigation tokens.
   */
  class UISystem {
    public:
      UISystem() = default;
      ~UISystem() = default;

      UISystem(const UISystem &) = delete;
      UISystem &operator=(const UISystem &) = delete;
      UISystem(UISystem &&) = delete;
      UISystem &operator=(UISystem &&) = delete;

      /** @brief Spawns and registers a uniquely named UI canvas sandbox workspace.
       *  @note The system assumes absolute unique allocation ownership of the created node map.
       *  @param name The identification key token for runtime lookups.
       *  @return A safe, non-owning reference pointer to the generated canvas workspace.
       */
      FLINT_API UIContext *createContext(std::string name);

      /** @brief Completely unloads the targeted context container and immediately releases its
       * bound VRAM elements.
       *  @warning If the targets match the current active context pointer, the engine state safely
       * switches back to nullptr.
       */
      FLINT_API void destroyContext(std::string name);

      /** @brief Queries the context map registry to extract a specific UI canvas reference block.
       *  @param name The target lookup tracking key string.
       *  @return A non-owning pointer to the matching context element, or nullptr if unrecognized.
       */
      [[nodiscard]] FLINT_API UIContext *getContext(const std::string &name) const;

      /** @brief Fetches the current user interface workspace layer targeted for frame inputs and
       *  draw pipelines.
       *  @return Pointer to the active operational UIContext canvas, or nullptr if none is
       *  currently focused.
       */
      [[nodiscard]] FLINT_API UIContext *getActiveContext() const;

      /** @brief Returns the current resolution scalar factor applied across the layout metric
       * generation loop. */
      [[nodiscard]] float getDisplayScale() const {
        return m_displayScale;
      }

      /** @brief Switches frame event processing focus directly over to a specific pre-registered
       *  context layout tree.
       *  @note Activating a new context automatically resets the internal axis deflection state
       *  filters.
       *  @param name The identifier token string of the targeted context canvas.
       */
      FLINT_API void setActiveContext(const std::string &name);

      /** @brief Sets the global layout transformation multiplier factor to support clean
       *  high-DPI/resolution rendering.
       *  @note Instantly propagates down into the active context tree view layer to mark text
       *  boundaries as dirty.
       */
      FLINT_API void setDisplayScale(float scale);

      /** @brief De-allocates focus assignments, forcing the active layout view track to return to
       *  null. */
      FLINT_API void clearActiveContext();

      /** @brief Advances frame animation trackers and ticking metrics within the currently active
       * UI context tree. */
      FLINT_API void update(float deltaTime) const;

      /**
       * @brief Translates raw platform engine input messages into structured, semantic UIEvent
       * actions.
       *
       * This method houses the engine's axis hysteresis state engine. Analog stick deflections from
       * gamepads are parsed against dual boundary limits (Schmitt trigger mechanism), converting
       * continuous float streams into discrete single-fire navigation commands. Cursor sweeps and
       * mechanical button actions skip this filter stage and are forwarded down to the tree
       * elements instantly.
       *
       * @param event The incoming platform-level raw application data wrapper.
       * @see UIContext::handleEvent, toUiEvent
       */
      FLINT_API void handleEvent(const AppEvent &event);

      /**
       * @brief Dispatches the active context layout node tree to push text structures and
       * primitives down to the rendering queue.
       * @note Must execute strictly inside a live master frame window block before the geometry
       * layout buffers are synchronized or flushed.
       * @param renderer The graphics submission batch instance that transforms node rectangles into
       * physical hardware drawing pipelines.
       */
      FLINT_API void render(UICanvas &canvas) const;

    private:
      std::unordered_map<std::string, std::unique_ptr<UIContext>>
          m_contexts; /**< Master memory ownership catalog tracking individual canvas spaces. */
      UIContext *m_activeContext = nullptr; /**< Non-owning runtime tracker mapping to the
                                               prioritized input recipient layer. */

      bool m_axisNavFiredX = false; /**< High-limit gate tracking status checking if the horizontal
                                       axis has dispatched an input step. */
      bool m_axisNavFiredY = false; /**< High-limit gate tracking status checking if the vertical
                                       axis has dispatched an input step. */

      static constexpr float NAV_FIRE_THRESHOLD = 0.8f; /**< Deflection peak boundary limit required
                 to trigger a discrete digital navigation action step. */
      static constexpr float NAV_RESET_THRESHOLD = 0.3f; /**< Snapping deadzone boundary drop-off
                  target required to clear the deflection safety latch. */

      float m_displayScale =
          1.0f; /**< Global metric layout transformation scaling coefficient metric. */
  };

}
