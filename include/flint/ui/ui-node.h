// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"
#include "flint/ui/ui-event.h"
#include "flint/ui/ui-types.h"

#include <memory>
#include <string>
#include <vector>

namespace Flint {
  class UIContext;
  class UICanvas;

  /**
   * @class UINode
   * @brief Abstract base class for all UI widgets, managing hierarchy tracking, layout passes, and
   * input routing.
   * @note Node trees can include their own child-nodes. For example, a UIPanel can house a UIButton
   * widget, which can in turn contain a UISprite. Example:
   * @code
   * UIPanel
   * ├── UIButton
   * │   └── UISprite
   * └── UISlider
   * @endcode
   */
  class UINode {
    public:
      virtual ~UINode() = default;

      /** @brief Recursively propagates a pointer back to the parent-managing workspace layer.
       * @note This acts as the context assembly loop. If a node mounting to a new tree carries
       * an identification string that collides with an existing registered asset, its ID is
       * cleared to prevent tree lookup failures.
       * @param context Non-owning reference link to the managing UIContext workspace canvas.
       */
      FLINT_API void setContext(UIContext *context);

      /** @brief Inserts a child widget to live inside this layout element container boundary.
       * @note This node assumes complete memory ownership of the sub-element unique pointer.
       * The target child automatically inherits this element's parent tracking context pointers.
       * @param child Unique pointer configuration block wrapper holding the sub-widget instance.
       */
      FLINT_API void addChild(std::unique_ptr<UINode> child);

      /** @brief Updates the relative local rendering position coordinates of this element block. */
      FLINT_API void setPosition(Vec2f position);

      /** @brief Get the node's relative local position.*/
      Vec2f getPosition() const {
        return m_localPosition;
      }

      /** @brief Assigns a manual static override layout budget footprint dimensions limit. */
      FLINT_API void setSize(Vec2f size);

      /** @brief Get the node's base size. */
      Vec2f getSize() const {
        return m_baseSize;
      }

      /** @brief Sets widget visibility.
       * @note Passing false completely hides the node (and its children), causing it
       * to not affect the layout of sibling nodes or receive any user interaction.
       */
      FLINT_API void setVisible(bool visible);

      /** @brief Enables or disables user interaction for this widget.
       *  @note Disabled widgets remain fully visible but ignore all user interaction.
       */
      FLINT_API void setEnabled(bool enabled);

      /**
       * @brief Sets a unique string identifier for this node.
       * @warning If the ID is already taken by another widget in the same UIContext, the
       * assignment is rejected and a warning is logged.
       * @param id The unique tracking name string for this widget.
       * @see UIContext::findById
       */
      FLINT_API void setID(std::string id);
      /** @brief Gets the unique lookup ID string of this node. */
      [[nodiscard]] FLINT_API const std::string &getId() const;

      /** @brief Gets the final screen-space bounding box calculated during the arrange pass. */
      [[nodiscard]] FLINT_API const Rect<float> &getLayoutRect() const;

      [[nodiscard]] bool isVisible() const {
        return m_visible;
      }

      [[nodiscard]] bool isEnabled() const {
        return m_enabled;
      }

      /** @brief Get the node's requested size from the measure pass. */
      [[nodiscard]] Vec2f getDesiredSize() const {
        return m_desiredSize;
      }

      /** @brief Get the list of this node's child nodes. */
      [[nodiscard]] const std::vector<std::unique_ptr<UINode>> &getChildren() const {
        return m_children;
      }

      /** @brief Sets whether this node is currently focused. */
      virtual void setFocused(bool focused) {
        m_focused = focused;
      }

      /** @brief Sets the text content for widgets that display text. */
      FLINT_API void setText(std::string text);
      /** @brief Gets the current text content of the widget. */
      [[nodiscard]] FLINT_API const std::string &getText() const;

      /** @brief Set the rendering font size in points. */
      FLINT_API void                   setFontSize(uint16_t fontSize);
      [[nodiscard]] FLINT_API uint16_t getFontSize() const;

      /** @brief Sets the base color of the widget. */
      FLINT_API void                setColor(Color color);
      [[nodiscard]] FLINT_API Color getColor() const;

      /** @brief Sets the base color of the widget.
       *  @deprecated Same as UINode::setColor and will eventually be deleted.
       */
      virtual void setNormalColor(Color color) {
        m_normalColor = color;
      }

      /** @brief Sets visual colors used when inputs hover across or lock selections on the widget
       * container. */
      virtual void setActiveColor(Color color) {
        m_activeColor = color;
      }

      /**
       * @brief Pass 1 of the layout engine: Crawls branches recursively to compute base display
       * boundaries requested by child assets.
       * @param constraints Spatial boundaries and global display density multipliers passed down by
       * parent vectors.
       */
      virtual FLINT_API void measure(UIConstraints constraints);

      /**
       * @brief Pass 2 of the layout engine: Evaluates layout adjustments to pin final screen
       * coordinate values to the tree structures.
       * @param rect The absolute coordinate grid budget segment assigned to this specific node box
       * by the parent manager.
       */
      virtual FLINT_API void arrange(const Rect<float> &rect);

      /** @brief Traverses active child collections to pass translated physical hardware inputs down
       * to focused widgets. */
      virtual FLINT_API void handleEvent(const UIEvent &event);

      /** @brief Pushes current styling rules and geometries straight down to the active pipeline
       * vertex drawing queue arrays. */
      virtual FLINT_API void render(UICanvas &canvas) const;

      /** @brief Dictates if keyboard selection trackers or gamepad vectors can snap control focuses
       * onto this item. */
      virtual bool isFocusable() const {
        return false;
      }

      /** @brief Computes true if a vector coordinate sits inside the spatial arrangement
       * bounding tracking layout box. */
      virtual FLINT_API bool hitTest(Vec2f point) const;

      /** @brief Assigns a custom typography description token mapping back to cached font elements.
       */
      void setFont(std::string name) {
        m_fontName = std::move(name);
      }

      /** @brief Assigns thickness parameters across structural type vectors (e.g., 400 for regular,
       * 700 for bold). */
      void setFontWeight(uint16_t weight) {
        m_fontWeight = weight;
      }

      void setTextOpticalBias(float bias) {
        m_textOpticalBias = bias;
      }

      [[nodiscard]] float getTextOpticalBias() const {
        return m_textOpticalBias;
      }

      /** @brief Dictates whether this widget captures directional inputs instead of passing them
       * to focus navigation.
       * @note Override this to return true for widgets that use keyboard or gamepad navigation for
       * internal values, like adjusting a slider or moving a text box caret.
       */
      virtual bool consumesDirectionalInput() const {
        return false;
      }

      [[nodiscard]] bool isFocused() const {
        return m_focused;
      }

      FLINT_API void setHorizontalAlign(UIAlign align);
      FLINT_API void setVerticalAlign(UIAlign align);

      [[nodiscard]] FLINT_API UIAlign getHorizontalAlign() const;
      [[nodiscard]] FLINT_API UIAlign getVerticalAlign() const;

      /** @brief Assigns dynamic expansion multipliers used to balance alignment distributions
       * inside sequential layout panels. */
      FLINT_API void setLayoutGrow(float grow);
      /** @brief Gets the dynamic expansion weight used inside stack layout grids. */
      [[nodiscard]] FLINT_API float getLayoutGrow() const;

    protected:
      std::string                          m_id;
      UINode                              *m_parent = nullptr;
      std::vector<std::unique_ptr<UINode>> m_children;

      Vec2f
          m_localPosition{}; /**< Relative rendering offset coordinates from the parent's origin. */
      Vec2f m_desiredSize{}; /**< Dimensions requested by this node during the measure pass. */
      Vec2f m_baseSize{};    /**< Explicit developer-overridden static size limits. */
      Rect<float>
          m_layoutRect{}; /**< Final calculated screen-space absolute layout bounding box. */

      bool  m_visible = true;
      bool  m_enabled = true;
      float m_displayScale = 1.0f;

      std::string m_fontName;
      uint16_t    m_fontWeight = 400;
      uint16_t    m_fontSize = 16;
      float       m_textOpticalBias = 0.f;

      std::string m_text;

      Color m_normalColor = Colors::white;
      Color m_activeColor = {0, 255, 0, 255};

      /** @brief Dynamically picks active color metrics using real-time
         interaction states. */
      virtual const Color &currentColor() const {
        return (m_hovered || m_focused) ? m_activeColor : m_normalColor;
      }

      bool m_hovered = false;
      bool m_focused = false;

      UIAlign m_horizontalAlign = UIAlign::Stretch;
      UIAlign m_verticalAlign = UIAlign::Start;
      float   m_layoutGrow = 0.f;

    private:
      UIContext *m_context = nullptr;

      /** @brief ID collision lookup in the active context.
       * @return True if an ID exists and isn't the current node.
       */
      bool idExists(const std::string &id) const;
  };
}
