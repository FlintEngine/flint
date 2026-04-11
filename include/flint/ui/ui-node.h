#pragma once
#include "flint/math/types.h"
#include "flint/ui/rendering/ui-renderer.h"
#include "flint/ui/ui-event.h"
#include "flint/ui/ui-types.h"

#include <memory>
#include <string>
#include <vector>

namespace Flint {
  class UINode {
    public:
      virtual ~UINode() = default;

      void addChild(std::unique_ptr<UINode> child);
      void setPosition(Vec2f position);
      void setSize(Vec2f size);
      void setVisible(bool visible);
      void setEnabled(bool enabled);

      [[nodiscard]] const Rect<float> &getLayoutRect() const;
      [[nodiscard]] const std::string &getId() const;

      [[nodiscard]] bool isVisible() const {
        return m_visible;
      }

      [[nodiscard]] bool isEnabled() const {
        return m_enabled;
      }

      [[nodiscard]] Vec2f getDesiredSize() const {
        return m_desiredSize;
      }

      [[nodiscard]] const std::vector<std::unique_ptr<UINode>> &getChildren() const {
        return m_children;
      }

      virtual void measure(UIConstraints constraints);
      virtual void arrange(const Rect<float> &rect);
      virtual void handleEvent(const UIEvent &event);
      virtual void render(UIRenderer &renderer) const;

      virtual bool isFocusable() const {
        return false;
      }

      virtual bool hitTest(Vec2f point) const;

    protected:
      std::string                          m_id;
      UINode                              *m_parent = nullptr;
      std::vector<std::unique_ptr<UINode>> m_children;

      Vec2f       m_localPosition{};
      Vec2f       m_desiredSize{};
      Vec2f       m_baseSize{16.f, 16.f};
      Rect<float> m_layoutRect{};
      bool        m_visible = true;
      bool        m_enabled = true;
      float       m_fontSize = 16.0f;
      float       m_displayScale = 1.0f;
  };
}
