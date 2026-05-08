#pragma once

#include "flint/ui/ui-event.h"
#include "flint/ui/ui-node.h"

#include <memory>
#include <string>
#include <vector>

namespace Flint {

  class UIRenderer;

  class UIContext {
    public:
      explicit UIContext(std::string name);
      ~UIContext();

      UIContext(const UIContext &) = delete;
      UIContext &operator=(const UIContext &) = delete;
      UIContext(UIContext &&) = delete;
      UIContext &operator=(UIContext &&) = delete;

      [[nodiscard]] const std::string &getName() const;

      void                  setRoot(std::unique_ptr<UINode> root);
      [[nodiscard]] UINode *getRoot() const;

      void update(float deltaTime);
      void handleEvent(const UIEvent &event);
      void render(UIRenderer &renderer) const;

      [[nodiscard]] UINode *findById(const std::string &id) const;

      [[nodiscard]] UINode     *getHoveredNode() const;
      [[nodiscard]] UINode     *getFocusedNode() const;
      [[nodiscard]] UIInputMode getInputMode() const;

      void setFocusedNode(UINode *node);
      void clearFocus();

      void setDisplayScale(float scale) {
        m_displayScale = scale;
      }

      void setInputMode(UIInputMode mode);

      [[nodiscard]] float getDisplayScale() const {
        return m_displayScale;
      }

    private:
      [[nodiscard]] UINode *findByIdRecursive(UINode *node, const std::string &id) const;
      UINode               *getNavigationStartNode(const std::vector<UINode *> &focusable) const;
      static void           findHitNode(UINode *node, Vec2f point, UINode *&result);

      std::string             m_name;
      std::unique_ptr<UINode> m_root;
      UINode                 *m_hoveredNode = nullptr;
      UINode                 *m_focusedNode = nullptr;
      float                   m_displayScale = 1.f;
      UIInputMode             m_inputMode = UIInputMode::Mouse;
  };

}
