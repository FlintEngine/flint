// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/math/types.h"

namespace Flint {
  class UICanvas;
  /**
   * @enum UIInputMode
   * @brief Defines the current active routing state for user interface interactions.
   * @note Automatically updated by the active UIContext based on incoming AppEvents.
   * @see UIContext::handleEvent, UIContext::setInputMode
   */
  enum class UIInputMode {
    Mouse,    /**<Interaction driven by cursor coordinates and physical clicks. */
    Keyboard, /**<Interaction driven by focus navigation keys. */
    Gamepad   /**<Interaction driven by direction, sticks, D-pad, and action buttons. */
  };

  /**
   * @enum UILayoutDirection
   * @brief Determines the layout axis along which a container positions its children.
   * @see UIPanel::arrange
   */
  enum class UILayoutDirection {
    None, /**<Disable layout flow; Children use absolute local coordinates. */
    Horizontal /**<Arranges children sequentially on the x-axis.*/,
    Vertical /**<Arranges children sequentially on the y-axis. */
  };

  /**
   * @enum UIAlign
   * @brief Determines how a child element aligns itself within its assigned layout slot.
   * @see UIPanel::alignedSize, UIPanel::alignedOffset, UIPanel::arrange
   */
  enum class UIAlign {
    Start,  /**< Aligns an element to the top or left boundary of the available slot. */
    Center, /**< Centers the element along the active layout cross-axis. */
    End,    /**< Aligns an element to the bottom or right boundary of the available slot. */
    Stretch /**< Forces the element's bounding box to expand and fill the available slot
               dimensions.*/
  };

  /**
   * @struct UIPadding
   * @brief Defines the internal spacing boundaries (in pixels) for UI layout containers.
   * @see UIPanel::measure, UIPanel::arrange
   */
  struct UIPadding {
      float top = 0.0f;    /**< Top internal offset in pixels. */
      float right = 0.0f;  /**< Right internal offset in pixels. */
      float bottom = 0.0f; /**< Bottom internal offset in pixels. */
      float left = 0.0f;   /**< Left internal offset in pixels. */
  };

  /**
   * @struct UIMargin
   * @brief Defines the exterior boundaries (in pixels) surrounding a UI element.
   * @see UIPanel::measure, UIPanel::arrange
   */
  struct UIMargin {
      float top = 0.0f;    /**< Top exterior offset in pixels. */
      float left = 0.0f;   /**< Left exterior offset in pixels. */
      float right = 0.0f;  /**< Right exterior offset in pixels. */
      float bottom = 0.0f; /**< Bottom exterior offset in pixels. */
  };

  /**
   * @struct UIConstraints
   * @brief Represents the boundary budget passed down the node tree during layout allocation.
   * @note Created by the context root and modified by parent containers before measuring
   * children.
   * @see UINode::measure, UIPanel::measure, UIButton::measure, UILabel::measure
   */
  struct UIConstraints {
      Vec2f minSize{};   /**< Minimum layout dimensions a node must occupy. */
      Vec2f maxSize{};   /**< Maximum layout dimensions a node is allowed to occupy. */
      float scale = 1.f; /**< Global UI display scale factor used for DPI/resolution scaling. */

      UICanvas *canvas =
          nullptr; /**< Optional context pointer required for font/string pixel measurement. */
  };

}