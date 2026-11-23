// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/ui/ui-node.h"
#include "flint/ui/widgets/sprite.h"

#include <functional>
#include <string>

namespace Flint {

  /** * @enum IconPlacement
   * @brief Specifies icon positioning relative to text.
   */
  enum class IconPlacement {
    Left, /**< Position the icon to the left of the text. */
    Right /**< Position the icon to the right of the text. */
  };

  /**
   * @class UIButton
   * @brief A clickable interactive text button widget supporting custom sprite icons.
   */
  class UIButton : public UINode {
    public:
      FLINT_API UIButton();
      FLINT_API explicit UIButton(std::string text);
      ~UIButton() override = default;

      /** @brief Registers a function callback executed upon click confirmation actions. */
      FLINT_API void setOnClick(std::function<void()> callback);

      /** @copydoc UINode::isFocusable
       * @note Returns true.
       */
      bool isFocusable() const override {
        return true;
      }

      /** @brief Evaluates spatial needs combining base label text grids with inner icon spacing gap
       * parameters. */
      FLINT_API void measure(UIConstraints constraints) override;
      FLINT_API void arrange(const Rect<float> &rect) override;

      /**
       * @brief Intercepts inputs to capture highlight triggers and selection execution operations.
       * @note Specifically watches for UIEventType::MouseClick packages to route execution triggers
       * down to registered callbacks.
       */
      FLINT_API void handleEvent(const UIEvent &event) override;
      FLINT_API void render(UICanvas &canvas) const override;

      /** @brief Embeds an asset image graphic item inside the structural margins of the widget. */
      void setIcon(std::unique_ptr<UISprite> icon, IconPlacement placement = IconPlacement::Left) {
        m_icon = std::move(icon);

        m_iconPlacement = placement;
      }

      /** @brief Adjusts the internal margin gap spacing applied between text layouts and the
       * embedded icon bounds. */
      void setIconGap(float gap) {
        m_iconGap = gap;
      }

    private:
      std::function<void()> m_onClick;

      /** @brief Internal validation engine block driving the safe invocation of click callback
       * chains. */
      void activate() const;

      std::unique_ptr<UISprite> m_icon;
      IconPlacement             m_iconPlacement = IconPlacement::Left;
      float                     m_iconGap = 4.f;
  };

}
