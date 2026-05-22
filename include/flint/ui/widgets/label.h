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

      void measure(UIConstraints constraints) override;
      void arrange(const Rect<float> &rect) override;
      void render(UIRenderer &renderer) const override;
  };

}
