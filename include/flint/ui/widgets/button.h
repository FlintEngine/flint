#pragma once

#include "flint/graphics/color.h"
#include "flint/ui/ui-node.h"
#include "flint/ui/widgets/sprite.h"

#include <functional>
#include <string>

namespace Flint {
  enum class IconPlacement {
    Left,
    Right
  };

  class UIButton : public UINode {
    public:
      UIButton() = default;
      explicit UIButton(std::string text);
      ~UIButton() override = default;

      void                             setText(const std::string &text);
      [[nodiscard]] const std::string &getText() const;

      void                setFontSize(uint16_t size);
      [[nodiscard]] float getFontSize() const;

      /** @brief Color used when the button is in its default (idle) state. */
      void setNormalColor(const Color &color);

      /** @brief Color used when the button is hovered or focused. */
      void setActiveColor(const Color &color);

      /** @brief Callback invoked when the button is activated. */
      void setOnClick(std::function<void()> callback);

      /** @brief Buttons participate in focus navigation. */
      bool isFocusable() const override {
        return true;
      }

      void measure(UIConstraints constraints) override;
      void arrange(const Rect<float> &rect) override;
      void handleEvent(const UIEvent &event) override;
      void render(UIRenderer &renderer) const override;

      void setFocused(bool focused);

      [[nodiscard]] bool isFocused() const {
        return m_focused;
      }

      void setIcon(std::unique_ptr<UISprite> icon, IconPlacement placement = IconPlacement::Left) {
        m_icon = std::move(icon);

        m_iconPlacement = placement;
      }

      void setIconGap(float gap) {
        m_iconGap = gap;
      }

    private:
      std::string           m_text;
      Color                 m_normalColor = Colors::white;
      Color                 m_activeColor = {0, 255, 0, 255};
      std::function<void()> m_onClick;

      bool m_hovered = false;
      bool m_focused = false;

      void                       activate() const;
      [[nodiscard]] const Color &currentColor() const;

      std::unique_ptr<UISprite> m_icon;
      IconPlacement             m_iconPlacement = IconPlacement::Left;
      float                     m_iconGap = 4.f;
  };

}
