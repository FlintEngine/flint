// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/ui/ui-event.h"
#include "flint/ui/ui-node.h"

#include <memory>
#include <string>
#include <vector>

namespace Flint {

  class UICanvas;

  /**
   * @class UIContext
   * @brief Manages an isolated user interface canvas workspace sandbox, hosting its own independent
   * node tree and interaction state trackers.
   *
   * UIContext represents a distinct UI layout layer (such as a Main Menu, Pause Overlay, or HUD).
   * It handles specialized spatial queries like pointer hit-testing, orchestrates keyboard/gamepad
   * focus tree navigation, and triggers the top-level dual-pass layout pipeline initialization
   * during the frame's rendering cycle.
   */
  class UIContext {
    public:
      /** @brief Instantiates a named user interface workspace canvas. */
      FLINT_API explicit UIContext(std::string name);
      FLINT_API ~UIContext();

      UIContext(const UIContext &) = delete;
      UIContext &operator=(const UIContext &) = delete;
      UIContext(UIContext &&) = delete;
      UIContext &operator=(UIContext &&) = delete;

      /** @brief Returns the identifier lookup key string assigned to this workspace context layer.
       */
      [[nodiscard]] FLINT_API const std::string &getName() const;

      /**
       * @brief Sets the root node of the UI hierarchy.
       * @note Takes absolute ownership of the node tree. Any existing root node,
       * along with active hover and focus states, is immediately dropped and cleared.
       * Assigning a new root automatically propagates this context pointer recursively down the
       * subtree.
       * @param root Unique pointer to the new root widget node.
       * @see UINode::setContext
       */
      FLINT_API void setRoot(std::unique_ptr<UINode> root);

      /** @brief Extracts a non-owning pointer to the base root element layout tracking map. */
      [[nodiscard]] FLINT_API UINode *getRoot() const;

      /** @brief Advances internal animation chronometers or custom ticking scripts linked across
       * the canvas layer. */
      FLINT_API void update(float deltaTime);

      /**
       * @brief Intercepts semantic UI framework event packets to calculate canvas spatial routing
       * updates.
       * @note Dynamically mutates focus states based on hardware transitions (e.g., clearing
       * focused nodes if a mouse movement event fires while currently navigating via gamepad or
       * keyboard mode).
       * @param event The translated input payload configuration packet.
       * @see UIInputMode, UIEventType
       */
      FLINT_API void handleEvent(const UIEvent &event);

      /**
       * @brief Intercepts semantic UI framework event packets to calculate canvas spatial routing
       * updates.
       * @note Dynamically mutates focus states based on hardware transitions (e.g., clearing
       * focused nodes if a mouse movement event fires while currently navigating via gamepad or
       * keyboard mode).
       * @param event The translated input payload configuration packet.
       * @see UIInputMode, UIEventType
       */
      FLINT_API void render(UICanvas &canvas) const;

      /**
       * @brief Performs a linear tree-search traversal to locate a specific element matching the
       * provided identifier token.
       * @note Runs at O(N) traversal costs across layout branches. For highly active frame loops,
       * cache the extracted widget pointer output locally inside the state initializer.
       * @param id The descriptive identifier search key string assigned via setID().
       * @return Pointer to the targeted object element, or nullptr if no matching ID block is
       * found.
       */
      [[nodiscard]] FLINT_API UINode *findById(const std::string &id) const;

      /** @brief Returns a non-owning pointer to the interactive widget currently sitting directly
       * beneath the mouse cursor bounding box. */
      [[nodiscard]] FLINT_API UINode *getHoveredNode() const;

      /** @brief Returns a non-owning pointer to the interactive widget currently holding active
       * keyboard or gamepad directional input priorities. */
      [[nodiscard]] FLINT_API UINode *getFocusedNode() const;

      /** @brief Extracts the persistent context tracking mode used to choose visual layouts and
       * prompt glyph representations. */
      [[nodiscard]] FLINT_API UIInputMode getInputMode() const;

      /**
       * @brief Explicitly shifts directional focus priorities straight to a target element node.
       * @note Safely informs the preceding node of its focus loss and updates internal highlight
       * state tracking variables.
       * @param node Non-owning raw reference pointer mapping to the prioritized target widget
       * element.
       */
      FLINT_API void setFocusedNode(UINode *node);

      /** @brief Strips focus flags cleanly away from all active tree elements, returning the canvas
       * interaction state back to resting values. */
      FLINT_API void clearFocus();

      /** @brief Sets a local resolution scale coefficient factor to properly offset layout metrics
       * for DPI matching targets. */
      void setDisplayScale(float scale) {
        if (m_displayScale != scale) {
          m_displayScale = scale;
          m_layoutDirty = true;
        }
      }

      /** @brief Modifies the active user interaction mode tracker state context. */
      FLINT_API void setInputMode(UIInputMode mode);

      /** @brief Extracts the local scale coefficient factor used to translate base pixel assets for
       * resolution alignment metrics. */
      [[nodiscard]] float getDisplayScale() const {
        return m_displayScale;
      }

      void addTexture(std::shared_ptr<GPUTexture> tex) {
        m_textures.push_back(std::move(tex));
      }

      std::unique_ptr<UINode> releaseRoot() {
        m_hoveredNode = nullptr;
        m_focusedNode = nullptr;
        m_textures.clear();
        return std::move(m_root);
      }

    private:
      /** @brief Inner recursive worker engine driving the tree traversal routine behind findById().
       */
      [[nodiscard]] UINode *findByIdRecursive(UINode *node, const std::string &id) const;

      /** @brief Internal focus tracker selector utility that prioritizes active focus metrics over
       * mouse hover boundaries when starting a navigation shift. */
      UINode *getNavigationStartNode(const std::vector<UINode *> &focusable) const;

      /** * @brief Traverses the visual node tree using reverse-depth branch loops to calculate
       * pixel coordinate pointer intersection paths.
       * @note Evaluates children from back to front (reverse iteration). This architecture ensures
       * that top-layer, overlapping floating graphics items correctly intercept clicks and hover
       * states before passing bounds tests to widgets sitting beneath them.
       */
      UINode *findHitNode(UINode *node, Vec2f point);

      std::string             m_name;
      std::unique_ptr<UINode> m_root;

      mutable bool  m_layoutDirty = true;
      mutable Vec2f m_lastLayoutSize;

      std::vector<std::shared_ptr<GPUTexture>> m_textures;

      UINode     *m_hoveredNode = nullptr;
      UINode     *m_focusedNode = nullptr;
      float       m_displayScale = 1.f;
      UIInputMode m_inputMode = UIInputMode::Mouse;
  };
}
