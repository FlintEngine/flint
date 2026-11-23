// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/ui/ui-node.h"
#include "flint/ui/ui-types.h"

namespace Flint {

  /**
   * @class UIPanel
   * @brief A container widget that arranges child nodes into sequential layout distributions.
   * * UIPanel supports Vertical, Horizontal, or absolute anchoring layouts. It evaluates
   * internal boundaries using configurable padding metrics, spaces children with specific gaps,
   * and dynamically divides empty space among flexible layout paths using child layoutGrow
   * coefficients.
   */
  class UIPanel : public UINode {
    public:
      UIPanel() = default;
      ~UIPanel() override = default;

      /** @brief Sets the layout axis direction along which children are sequentially stacked. */
      FLINT_API void setLayout(UILayoutDirection direction);

      /** @brief Gets the active layout axis stacking direction. */
      [[nodiscard]] UILayoutDirection getLayout() const {
        return m_direction;
      }

      /** @brief Space added inside the panel border on all four sides. */
      FLINT_API void setPadding(UIPadding padding);

      [[nodiscard]] const UIPadding &getPadding() const {
        return m_padding;
      }

      /** @brief Gap inserted between consecutive children (pixels). Default: 8. */
      FLINT_API void setGap(float gap);

      [[nodiscard]] float getGap() const {
        return m_gap;
      }

      /**
       * @brief Accumulates the child node sizes along the layout axis, adding border paddings.
       */
      FLINT_API void measure(UIConstraints constraints) override;

      /**
       * @brief Computes and maps specific layout regions for all children.
       * @note Processes flexible spacing grids by dividing unallocated layout spaces
       * based on the layoutGrow properties tracked across child node listings.
       */
      FLINT_API void arrange(const Rect<float> &rect) override;
      FLINT_API void render(UICanvas &canvas) const override;

    private:
      UILayoutDirection m_direction = UILayoutDirection::Vertical;
      UIPadding         m_padding = {};
      float             m_gap = 8.0f;
  };

}
