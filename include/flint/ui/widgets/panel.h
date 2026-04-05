#pragma once

#include "flint/ui/ui-node.h"
#include "flint/ui/ui-types.h"

namespace Flint {

  class UIPanel : public UINode {
    public:
      UIPanel() = default;
      ~UIPanel() override = default;

      /** @brief Axis along which children are stacked. Default: Vertical. */
      void setLayout(UILayoutDirection direction);

      [[nodiscard]] UILayoutDirection getLayout() const {
        return m_direction;
      }

      /** @brief Space added inside the panel border on all four sides. */
      void setPadding(UIPadding padding);

      [[nodiscard]] const UIPadding &getPadding() const {
        return m_padding;
      }

      /** @brief Gap inserted between consecutive children (pixels). Default: 8. */
      void setSpacing(float spacing);

      [[nodiscard]] float getSpacing() const {
        return m_spacing;
      }

      void measure(UIConstraints constraints) override;
      void arrange(const Rect<float> &rect) override;
      void render(UIRenderer &renderer) const override;

    private:
      UILayoutDirection m_direction = UILayoutDirection::Vertical;
      UIPadding         m_padding = {};
      float             m_spacing = 8.0f;
  };

}
