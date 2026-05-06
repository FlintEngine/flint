#pragma once

#include "flint/graphics/color.h"
#include "flint/ui/rendering/ui-renderer.h"
#include "flint/ui/ui-node.h"

#include <string>

namespace Flint {

  class UILabel : public UINode {
    public:
      UILabel() = default;
      explicit UILabel(std::string text);
      ~UILabel() override = default;

      void                             setText(std::string text);
      [[nodiscard]] const std::string &getText() const;

      void                setFontSize(uint16_t fontSize);
      [[nodiscard]] float getFontSize() const;

      void                       setColor(const Color &color);
      [[nodiscard]] const Color &getColor() const;

      void measure(UIConstraints constraints) override;
      void render(UIRenderer &renderer) const override;

    private:
      std::string m_text;
      Color       m_color = Colors::white;
  };

}
