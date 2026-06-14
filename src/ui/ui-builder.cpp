#include "flint/ui/widgets/button.h"
#include "flint/ui/widgets/label.h"
#include "flint/ui/widgets/panel.h"
#include "flint/ui/widgets/slider.h"
#include "flint/ui/widgets/sprite.h"

#include <flint/ui/ui-builder.h>

namespace Flint {
  UIBuilder::UIBuilder() {
    registerComponent("panel", []() { return std::make_unique<UIPanel>(); });
    registerComponent("button", []() { return std::make_unique<UIButton>(); });
    registerComponent("label", []() { return std::make_unique<UILabel>(); });
    registerComponent("slider", []() { return std::make_unique<UISlider>(); });
    registerComponent("sprite", []() { return std::make_unique<UISprite>(); });
  }

  std::unique_ptr<UIContext> UIBuilder::build(const Context &parsedData) {
    spdlog::info("Building native UI Context architecture layer: {}", parsedData.name);
    auto context = std::make_unique<UIContext>(parsedData.name);

    if (auto rootNode = buildNode(parsedData.rootNode)) {
      context->setRoot(std::move(rootNode));
    }
    m_rootContext = context.get();
    return context;
  }

  std::unique_ptr<UINode> UIBuilder::buildNode(const Node &dataNode) {
    std::unique_ptr<UINode> node = nullptr;

    if (dataNode.type == "context") {
      auto structuralRoot = std::make_unique<UIPanel>();
      structuralRoot->setLayout(UILayoutDirection::Vertical);
      for (const auto &childData : dataNode.children) {
        if (auto childnode = buildNode(childData)) {
          structuralRoot->addChild(std::move(childnode));
        }
      }
      return structuralRoot;
    }

    auto it = m_registry.find(dataNode.type);
    if (it == m_registry.end()) {
      spdlog::warn("Unrecognized layout token node: '{}'. Element skipped.", dataNode.type);
      return nullptr;
    }

    node = it->second();

    if (!dataNode.id.empty()) {
      node->setID(dataNode.id);
    }
    if (!dataNode.textContent.empty()) {
      node->setText(dataNode.textContent);
    }

    applyAttributes(node.get(), dataNode);

    for (const auto &childData : dataNode.children) {
      if (dataNode.type == "button" && childData.type == "sprite") {
        continue;
      }

      if (auto childnode = buildNode(childData)) {
        node->addChild(std::move(childnode));
      }
    }

    return node;
  };

  void UIBuilder::applyAttributes(UINode *node, const Node &dataNode) {
    if (!node) {
      return;
    }

    for (const auto &prop : dataNode.properties) {
      if (prop.name == "font-size") {
        node->setFontSize(static_cast<uint16_t>(std::stoi(prop.value)));
      } else if (prop.name == "font-weight") {
        node->setFontWeight(static_cast<uint16_t>(std::stoi(prop.value)));
      } else if (prop.name == "horizontal-align") {
        node->setHorizontalAlign(UIParser::parseAlign(prop.value));
      } else if (prop.name == "vertical-align") {
        node->setVerticalAlign(UIParser::parseAlign(prop.value));
      } else if (prop.name == "layout-grow") {
        node->setLayoutGrow(std::stof(prop.value));
      } else if (prop.name == "disabled") {
        node->setEnabled(!std::stoi(prop.value));
      } else if (prop.name == "color") {
        node->setColor(UIParser::parseColor(prop.value));
      } else if (prop.name == "hover-color") {
        node->setActiveColor(UIParser::parseColor(prop.value));
      }
    }

    if (auto slider = dynamic_cast<UISlider *>(node)) {
      float min = 0.f, max = 1.f, step = 0.01f, value = 0.f;
      bool  hasValue = false, hasRange = false;

      for (const auto &prop : dataNode.properties) {
        if (prop.name == "min") {
          min = std::stof(prop.value);
          hasRange = true;
        } else if (prop.name == "max") {
          max = std::stof(prop.value);
          hasRange = true;
        } else if (prop.name == "step") {
          step = std::stof(prop.value);
          hasRange = true;
        } else if (prop.name == "value") {
          value = std::stof(prop.value);
          hasValue = true;
        } else if (prop.name == "trackbar-color") {
          slider->setTrackColor(UIParser::parseColor(prop.value));
        } else if (prop.name == "thumb-color") {
          slider->setThumbColor(UIParser::parseColor(prop.value));
        } else if (prop.name == "fill-color") {
          slider->setFillColor(UIParser::parseColor(prop.value));
        } else if (prop.name == "thumb-height") {
          slider->setThumbHeight(std::stof(prop.value));
        } else if (prop.name == "thumb-width") {
          slider->setThumbWidth(std::stof(prop.value));
        }
      }

      if (hasRange) {
        slider->setProperties({.min = min, .max = max, .step = step});
      }
      if (hasValue) {
        slider->setValue(value);
      }
    }

    else if (auto panel = dynamic_cast<UIPanel *>(node)) {
      for (const auto &prop : dataNode.properties) {
        if (prop.name == "layout") {
          panel->setLayout(UIParser::parseLayoutDirection(prop.value));
        } else if (prop.name == "spacing") {
          panel->setSpacing(std::stof(prop.value));
        } else if (prop.name == "padding") {
          panel->setPadding(UIParser::parsePadding(prop.value));
        }
      }
    }
  }
}
