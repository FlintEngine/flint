// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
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
      FLINT_API explicit UILabel(std::string text);
      ~UILabel() override = default;
      /**
       * @brief Computes text bounds using the system text engine.
       * @note Queries UICanvas::measureText with the current string, font size, and weight.
       */
      FLINT_API void measure(UIConstraints constraints) override;
      FLINT_API void arrange(const Rect<float> &rect) override;
      FLINT_API void render(UICanvas &canvas) const override;
  };

}
