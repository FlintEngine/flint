// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/widgets/slider.h"

#include "flint/graphics/types/color.h"
#include "flint/ui/ui-canvas.h"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cmath>

namespace Flint {

  void UISlider::setProperties(SliderProperties properties) {
    if (properties.min > properties.max) {
      std::swap(properties.min, properties.max);
    }

    properties.step = std::max(0.f, properties.step);

    m_properties = properties;
    setValue(m_value);
  }

  void UISlider::setRange(float min, float max) {
    if (min > max) {
      std::swap(min, max);
    }
    m_properties.min = min;
    m_properties.max = max;
    setValueInternal(m_value, false);
  }

  void UISlider::setStyle(const SliderStyle &style) {
    m_sliderStyle = style;
    m_sliderStyle.trackHeight = std::max(0.f, m_sliderStyle.trackHeight);
    m_sliderStyle.thumbHeight = std::max(0.f, m_sliderStyle.thumbHeight);
    m_sliderStyle.thumbWidth = std::max(0.f, m_sliderStyle.thumbWidth);
  }

  void UISlider::setTrackHeight(float height) {
    m_sliderStyle.trackHeight = std::max(0.f, height);
  }

  void UISlider::setThumbHeight(float height) {
    m_sliderStyle.thumbHeight = std::max(0.f, height);
  }

  void UISlider::setThumbWidth(float width) {
    m_sliderStyle.thumbWidth = std::max(0.f, width);
  }

  void UISlider::setTrackColor(const Color &color) {
    m_sliderStyle.trackColor = color;
  }

  void UISlider::setFillColor(const Color &color) {
    m_sliderStyle.fillColor = color;
  }

  void UISlider::setThumbColor(const Color &color) {
    m_sliderStyle.thumbColor = color;
  }

  float UISlider::applyStep(float value) const {
    if (m_properties.step <= 0.f) {
      return value;
    }

    return std::round((value - m_properties.min) / m_properties.step) * m_properties.step +
           m_properties.min;
  }

  void UISlider::setValue(float value) {
    setValueInternal(value, true);
  }

  void UISlider::setFocused(bool focused) {
    UINode::setFocused(focused);
  }

  void UISlider::measure(UIConstraints constraints) {
    m_displayScale = constraints.scale;

    const float defaultWidth = 240.f * m_displayScale;
    const float defaultHeight = std::max(m_sliderStyle.thumbHeight, m_sliderStyle.trackHeight) *
                                m_displayScale;

    const float width = m_baseSize.x > 0.f ? m_baseSize.x * m_displayScale
                                           : std::min(defaultWidth, constraints.maxSize.x);

    const float height = m_baseSize.y > 0.f ? m_baseSize.y * m_displayScale : defaultHeight;

    m_desiredSize = {
        std::clamp(width, constraints.minSize.x, constraints.maxSize.x),
        std::clamp(height, constraints.minSize.y, constraints.maxSize.y),
    };
  }

  void UISlider::arrange(const Rect<float> &rect) {
    UINode::arrange(rect);
  }

  void UISlider::handleEvent(const UIEvent &event) {
    if (!isVisible() || !isEnabled()) {
      m_dragging = false;
      return;
    }

    const float navigationStep = m_properties.step > 0.f
                                     ? m_properties.step
                                     : std::max((m_properties.max - m_properties.min) * 0.01f,
                                                0.001f);

    switch (event.type) {
      case UIEventType::MouseButtonDown:
        {
          if (event.mouseButton == SDL_BUTTON_LEFT && hitTest(event.mousePosition)) {
            m_dragging = true;
            updateValueFromMouse(event.mousePosition);
          }
          break;
        }

      case UIEventType::MouseMove:
        {
          m_hovered = hitTest(event.mousePosition);
          if (m_dragging) {
            updateValueFromMouse(event.mousePosition);
          }
          break;
        }

      case UIEventType::MouseButtonUp:
        {
          if (event.mouseButton == SDL_BUTTON_LEFT && m_dragging) {
            updateValueFromMouse(event.mousePosition);
            m_dragging = false;
          }
          break;
        }

      case UIEventType::NavigateLeft:
        {
          if (isFocused()) {
            setValueInternal(m_value - navigationStep, true);
          }
          break;
        }

      case UIEventType::NavigateRight:
        {
          if (isFocused()) {
            setValueInternal(m_value + navigationStep, true);
          }
          break;
        }

      default:
        {
          break;
        }
    }

    UINode::handleEvent(event);
  }

  void UISlider::render(UICanvas &canvas) const {
    if (!isVisible()) {
      return;
    }

    const auto &bounds = getLayoutRect();

    const float scaledTrackHeight = m_sliderStyle.trackHeight * m_displayScale;
    const float scaledThumbWidth = m_sliderStyle.thumbWidth * m_displayScale;
    const float scaledThumbHeight = m_sliderStyle.thumbHeight * m_displayScale;

    const float centerY = bounds.position.y + bounds.size.y * 0.5f;
    const float trackY = centerY - scaledTrackHeight * 0.5f;

    Rect<float> track{
        {bounds.position.x,            trackY},
        {    bounds.size.x, scaledTrackHeight},
    };

    const float t = getNormalizedValue();

    Rect<float> fill{
        {bounds.position.x,            trackY},
        {bounds.size.x * t, scaledTrackHeight},
    };

    const float thumbX = bounds.position.x + bounds.size.x * t - scaledThumbWidth * 0.5f;

    Rect<float> thumb{
        {          thumbX, centerY - scaledThumbHeight * 0.5f},
        {scaledThumbWidth,                  scaledThumbHeight},
    };

    canvas.drawRect(track, m_sliderStyle.trackColor);
    canvas.drawRect(fill, m_sliderStyle.fillColor);
    canvas.drawRect(thumb, currentColor());

    UINode::render(canvas);
  }

  bool UISlider::hitTest(Vec2f point) const {
    return UINode::hitTest(point);
  }

  const Color &UISlider::currentColor() const {
    return (m_hovered || m_focused || m_dragging) ? m_activeColor : m_sliderStyle.thumbColor;
  }

  void UISlider::setValueInternal(float value, bool notify) {
    value = applyStep(value);
    value = std::clamp(value, m_properties.min, m_properties.max);

    if (std::abs(value - m_value) <= 0.0001f) {
      return;
    }

    m_value = value;

    if (notify && m_onChange) {
      m_onChange(m_value);
    }
  }

  void UISlider::updateValueFromMouse(Vec2f mousePosition) {
    const auto bounds = m_layoutRect;

    if (bounds.size.x <= 0.f) {
      return;
    }

    const float localX = mousePosition.x - bounds.position.x;
    const float t = std::clamp(localX / bounds.size.x, 0.f, 1.f);

    setValueInternal(m_properties.min + (m_properties.max - m_properties.min) * t, true);
  }

  void UISlider::onChange(std::function<void(float)> callback) {
    m_onChange = std::move(callback);
  }

  float UISlider::getNormalizedValue() const {
    const float range = m_properties.max - m_properties.min;

    if (range <= 0.f) {
      return 0.f;
    }

    return std::clamp((m_value - m_properties.min) / range, 0.f, 1.f);
  }
}