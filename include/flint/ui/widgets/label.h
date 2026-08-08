// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/graphics/types/color.h"
#include "flint/ui/ui-canvas.h"
#include "flint/ui/ui-node.h"

#include <string>

namespace Flint {

  /**
   * @class UILabel
   * @brief A non-interactive text rendering widget.
   * * Uses the primary text property fields inherited from UINode. During the measure pass,
   * it queries the active text engine via the pipeline renderer to compute the exact width
   * and height bounds required by the string payload.
   */
  class UILabel : public UINode {
    public:
      /** @brief Instantiates a text label with an initial string payload. */
      UILabel() = default;
      explicit UILabel(std::string text);
      ~UILabel() override = default;
      /**
       * @brief Computes text bounds using the system text engine.
       * @note Queries UICanvas::measureText with the current string, font size, and weight.
       */
      void measure(UIConstraints constraints) override;
      void arrange(const Rect<float> &rect) override;
      void render(UICanvas &canvas) const override;
  };

}
