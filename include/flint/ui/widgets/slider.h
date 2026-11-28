// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/ui/ui-node.h"

#include <functional>

namespace Flint {

  /**
   * @class UISlider
   * @brief An interactive value-selector bar supporting mouse dragging and gamepad focus
   * adjustments.
   */
  class UISlider : public UINode {
    public:
      /** @struct SliderProperties
       * @brief Architectural constraints governing value clamping and stepping metrics.
       */
      struct SliderProperties {
          float min = 0.f;   /**< Absolute minimum clamped limit. */
          float max = 1.f;   /**< Absolute maximum clamped limit. */
          float step = 0.1f; /**< Value resolution delta. Step calculations scale relative to the
                                min parameter bounds. */
      };

      /** @struct SliderStyle
       * @brief Visual properties defining the slider track, fill area, and thumb indicator.
       */
      struct SliderStyle {
          float trackHeight = 6.f;
          float thumbWidth = 8.f;
          float thumbHeight = 6.f;
          Color trackColor = {70, 70, 70, 255};
          Color fillColor = {180, 180, 180, 255};
          Color thumbColor = {230, 230, 230, 255};
      };

      UISlider() = default;
      ~UISlider() noexcept override = default;
      /** @brief Assigns minimum, maximum, and quantization stepping properties. */
      FLINT_API void setProperties(SliderProperties properties);

      /** @brief Sets the absolute functional minimum and maximum selection boundaries. */
      FLINT_API void setRange(float min, float max);

      /** @brief Overrides the visual style parameters for the track and slider handles. */
      FLINT_API void setStyle(const SliderStyle &style);
      FLINT_API void setTrackHeight(float height);
      FLINT_API void setThumbWidth(float width);
      FLINT_API void setThumbHeight(float height);
      FLINT_API void setThumbColor(const Color &color);
      FLINT_API void setFillColor(const Color &color);
      FLINT_API void setTrackColor(const Color &color);

      /**
       * @brief Snaps a raw value to the nearest incremental step boundary configuration.
       * @param value The raw unbound scalar input value.
       * @return The value rounded to the nearest active incremental step.
       */
      FLINT_API float applyStep(float value) const;

      /** @brief Sets the tracking selection value directly, applying steps and clamps. */
      FLINT_API void setValue(float value);

      [[nodiscard]] const SliderProperties &getProperties() const {
        return m_properties;
      }

      [[nodiscard]] const SliderStyle &getStyle() const {
        return m_sliderStyle;
      }

      /** @brief Gets the current stepped, clamped value of the slider. */
      [[nodiscard]] const float &getValue() const {
        return m_value;
      }

      FLINT_API void setFocused(bool focused) override;
      FLINT_API void measure(UIConstraints constraints) override;
      FLINT_API void arrange(const Rect<float> &rect) override;

      /**
       * @brief Routes interaction updates, translating drag motions and directional navigations.
       * @note Catches UIEventType::NavigateLeft and UIEventType::NavigateRight packets
       * while focused to allow gamepad/keyboard modifications.
       */
      FLINT_API void handleEvent(const UIEvent &event) override;

      /** @brief Draws the slider track background, active fill bar, and handle quad. */
      FLINT_API void render(UICanvas &canvas) const override;

      /** @copydoc UINode::consumesDirectionalInput
       * @note Returns true to block focus shifts while adjusting slider values.
       */
      bool consumesDirectionalInput() const override {
        return true;
      }

      /** @copydoc UINode::isFocusable
       * @note Returns true.
       */
      bool isFocusable() const override {
        return true;
      }

      /** @brief Registers a function callback to execute whenever the slider value mutations occur.
       */
      FLINT_API void onChange(std::function<void(float)> callback);

      FLINT_API bool hitTest(Vec2f point) const override;

    protected:
      /** @brief Resolves handle colors by evaluating hover, active focus, and dragging parameters.
       */
      FLINT_API const Color &currentColor() const override;

    private:
      void                setValueInternal(float value, bool notify);
      void                updateValueFromMouse(Vec2f mousePosition);
      [[nodiscard]] float getNormalizedValue() const;

      SliderProperties m_properties{};
      SliderStyle      m_sliderStyle{};
      float            m_value = 0.f;

      bool                       m_dragging = false;
      std::function<void(float)> m_onChange;
  };
}
