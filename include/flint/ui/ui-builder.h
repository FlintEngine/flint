#pragma once
#include "flint/ui/ui-context.h"
#include "flint/ui/ui-node.h"
#include "flint/ui/ui-parser.h"

#include <spdlog/spdlog.h>

#include <functional>
#include <memory>
#include <unordered_map>

namespace Flint {
  class UIBuilder {
    public:
      UIBuilder();
      std::unique_ptr<UIContext> build(const Context &parsedData);

    private:
      UIContext *m_rootContext = nullptr;
      using FactoryFunc = std::function<std::unique_ptr<UINode>()>;
      std::unordered_map<std::string, FactoryFunc> m_registry;

      void registerComponent(const std::string &type, FactoryFunc func) {
        m_registry[type] = func;
      }

      std::unique_ptr<UINode> buildNode(const Node &dataNode);

      void applyAttributes(UINode *node, const Node &dataNode);
  };
}