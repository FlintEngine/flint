// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/ui-builder.h"

#include "flint/ui/widgets/button.h"
#include "flint/ui/widgets/label.h"
#include "flint/ui/widgets/panel.h"
#include "flint/ui/widgets/slider.h"
#include "flint/ui/widgets/sprite.h"
#include "flint/utils/utils.h"

#include <ranges>

namespace Flint {

  UIBuilder::UIBuilder(IAssetLoader &assetLoader, SDL_GPUDevice *device)
    : m_assetLoader(assetLoader),
      m_device(device) {
    registerComponent("panel", []() { return std::make_unique<UIPanel>(); });
    registerComponent("button", []() { return std::make_unique<UIButton>(); });
    registerComponent("label", []() { return std::make_unique<UILabel>(); });
    registerComponent("slider", []() { return std::make_unique<UISlider>(); });

    registerComponent("sprite", [this](const Node &node) -> std::unique_ptr<UINode> {
      std::string src;
      for (const auto &prop : node.properties) {
        if (Utilities::equalsIgnoreCase(prop.name, "src")) {
          src = prop.value;
          break;
        }
      }
      if (src.empty()) {
        FLINT_ENGINE_WARN("[UIBuilder] <sprite> missing 'src'");
        return nullptr;
      }

      auto texture = loadTexture(src, m_device);
      if (!texture) {
        return nullptr;
      }
      FLINT_ENGINE_INFO("[UIBuilder] Created sprite with texture: {}", src);
      return std::make_unique<UISprite>(*texture);
    });
  }

  void UIBuilder::build(UIContext &context, const Context &parsedData) {
    m_usedTextures.clear();
    FLINT_ENGINE_DEBUG("Building UI context: {}", parsedData.name);
    if (auto root = buildNode(parsedData.rootNode)) {
      context.setRoot(std::move(root));
    }
    for (const auto &src : m_usedTextures) {
      context.addTexture(m_textureCache.at(src));
    }
  }

  std::unique_ptr<UINode> UIBuilder::buildNode(const Node &dataNode) {
    std::unique_ptr<UINode> node = nullptr;

    if (Utilities::equalsIgnoreCase(dataNode.type, "context")) {
      auto structuralRoot = std::make_unique<UIPanel>();
      structuralRoot->setLayout(UILayoutDirection::Vertical);
      for (const auto &childData : dataNode.children) {
        if (auto childNode = buildNode(childData)) {
          structuralRoot->addChild(std::move(childNode));
        }
      }
      return structuralRoot;
    }

    auto it = m_registry.find(dataNode.type);
    if (it == m_registry.end()) {
      FLINT_ENGINE_WARN("Unrecognized layout token node: '{}'. Element skipped.", dataNode.type);
      return nullptr;
    }

    node = it->second(&dataNode);
    if (!node) {
      return nullptr;
    }

    if (!dataNode.id.empty()) {
      node->setID(dataNode.id);
    }
    if (!dataNode.textContent.empty()) {
      node->setText(dataNode.textContent);
    }

    applyAttributes(node.get(), dataNode);

    if (Utilities::equalsIgnoreCase(dataNode.type, "button")) {
      auto *btn = dynamic_cast<UIButton *>(node.get());

      IconPlacement placement = IconPlacement::Left;
      bool          explicitPlacement = false;

      for (const auto &prop : dataNode.properties) {
        if (Utilities::equalsIgnoreCase(prop.name, "icon-placement")) {
          placement = Utilities::equalsIgnoreCase(prop.value, "right") ? IconPlacement::Right
                                                                       : IconPlacement::Left;
          explicitPlacement = true;
          break;
        }
      }

      if (!explicitPlacement) {
        placement = dataNode.textBeforeChildren ? IconPlacement::Right : IconPlacement::Left;
      }

      for (const auto &child : dataNode.children) {
        if (Utilities::equalsIgnoreCase(child.type, "sprite")) {
          std::string src;
          for (const auto &prop : child.properties) {
            if (Utilities::equalsIgnoreCase(prop.name, "src")) {
              src = prop.value;
              break;
            }
          }
          if (!src.empty()) {
            auto tex = loadTexture(src, m_device);
            if (tex) {
              auto sprite = std::make_unique<UISprite>(*tex);

              Vec2f size = {sprite->getSize().x, sprite->getSize().y};
              Vec2f pos = {0.f, 0.f};
              for (const auto &prop : child.properties) {
                if (Utilities::equalsIgnoreCase(prop.name, "height")) {
                  UIParser::parseFloat(prop.value, size.y);
                } else if (Utilities::equalsIgnoreCase(prop.name, "width")) {
                  UIParser::parseFloat(prop.value, size.x);
                } else if (Utilities::equalsIgnoreCase(prop.name, "x")) {
                  UIParser::parseFloat(prop.value, pos.x);
                } else if (Utilities::equalsIgnoreCase(prop.name, "y")) {
                  UIParser::parseFloat(prop.value, pos.y);
                }
              }

              sprite->setSize(size);
              sprite->setPosition(pos);
              btn->setIcon(std::move(sprite), placement);
            }
          }
        }
      }
    } else {
      for (const auto &child : dataNode.children) {
        auto childNode = buildNode(child);
        if (childNode) {
          node->addChild(std::move(childNode));
        }
      }
    }

    return node;
  };

  void UIBuilder::applyAttributes(UINode *node, const Node &dataNode) {
    if (!node) {
      return;
    }
    for (const auto &prop : dataNode.properties) {
      if (Utilities::equalsIgnoreCase(prop.name, "font-family")) {
        node->setFont(prop.value);
      } else if (Utilities::equalsIgnoreCase(prop.name, "font-size")) {
        if (int fontSize; UIParser::parseInt(prop.value, fontSize)) {
          node->setFontSize(fontSize);
        }
      } else if (Utilities::equalsIgnoreCase(prop.name, "font-weight")) {
        if (int weight; UIParser::parseInt(prop.value, weight)) {
          node->setFontWeight(static_cast<uint16_t>(weight));
        }

      } else if (Utilities::equalsIgnoreCase(prop.name, "optical-bias")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setTextOpticalBias(val);
        }
      } else if (Utilities::equalsIgnoreCase(prop.name, "horizontal-align")) {
        node->setHorizontalAlign(UIParser::parseAlign(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "vertical-align")) {
        node->setVerticalAlign(UIParser::parseAlign(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "layout-grow")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setLayoutGrow(val);
        }

      } else if (Utilities::equalsIgnoreCase(prop.name, "disabled")) {
        node->setEnabled(!UIParser::parseBool(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "color")) {
        node->setColor(UIParser::parseColor(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "hover-color")) {
        node->setActiveColor(UIParser::parseColor(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "visible")) {
        node->setVisible(UIParser::parseBool(prop.value));
      } else if (Utilities::equalsIgnoreCase(prop.name, "height")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setSize({node->getSize().x, val});
        }
      } else if (Utilities::equalsIgnoreCase(prop.name, "width")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setSize({val, node->getSize().y});
        }
      } else if (Utilities::equalsIgnoreCase(prop.name, "x")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setPosition({val, node->getPosition().y});
        }
      } else if (Utilities::equalsIgnoreCase(prop.name, "y")) {
        if (float val; UIParser::parseFloat(prop.value, val)) {
          node->setPosition({node->getPosition().x, val});
        }
      }
    }
    if (auto button = dynamic_cast<UIButton *>(node)) {
      for (const auto &prop : dataNode.properties) {
        if (Utilities::equalsIgnoreCase(prop.name, "gap")) {
          if (float val; UIParser::parseFloat(prop.value, val)) {
            button->setIconGap(val);
          }
        }
      }
    }
    if (auto slider = dynamic_cast<UISlider *>(node)) {
      float min = 0.f, max = 1.f, step = 0.01f, value = 0.f;
      bool  hasValue = false, hasRange = false;

      for (const auto &prop : dataNode.properties) {
        if (Utilities::equalsIgnoreCase(prop.name, "min")) {
          UIParser::parseFloat(prop.value, min);
          hasRange = true;
        } else if (Utilities::equalsIgnoreCase(prop.name, "max")) {
          UIParser::parseFloat(prop.value, max);
          hasRange = true;
        } else if (Utilities::equalsIgnoreCase(prop.name, "step")) {
          UIParser::parseFloat(prop.value, step);
          hasRange = true;
        } else if (Utilities::equalsIgnoreCase(prop.name, "value")) {
          UIParser::parseFloat(prop.value, value);
          hasValue = true;
        } else if (Utilities::equalsIgnoreCase(prop.name, "trackbar-color")) {
          slider->setTrackColor(UIParser::parseColor(prop.value));
        } else if (Utilities::equalsIgnoreCase(prop.name, "thumb-color")) {
          slider->setThumbColor(UIParser::parseColor(prop.value));
        } else if (Utilities::equalsIgnoreCase(prop.name, "fill-color")) {
          slider->setFillColor(UIParser::parseColor(prop.value));
        } else if (Utilities::equalsIgnoreCase(prop.name, "height") ||
                   Utilities::equalsIgnoreCase(prop.name, "width")) {
          continue;
        } else if (Utilities::equalsIgnoreCase(prop.name, "track-height")) {
          if (float height; UIParser::parseFloat(prop.value, height)) {
            slider->setTrackHeight(height);
          }
        } else if (Utilities::equalsIgnoreCase(prop.name, "thumb-height")) {
          if (float height; UIParser::parseFloat(prop.value, height)) {
            slider->setThumbHeight(height);
          }
        } else if (Utilities::equalsIgnoreCase(prop.name, "thumb-width")) {
          if (float width; UIParser::parseFloat(prop.value, width)) {
            slider->setThumbWidth(width);
          }
        }
      }

      if (hasRange) {
        slider->setProperties({.min = min, .max = max, .step = step});
      }
      if (hasValue) {
        slider->setValue(value);
      }
    } else if (auto panel = dynamic_cast<UIPanel *>(node)) {
      for (const auto &prop : dataNode.properties) {
        if (Utilities::equalsIgnoreCase(prop.name, "layout")) {
          panel->setLayout(UIParser::parseLayoutDirection(prop.value));
        } else if (Utilities::equalsIgnoreCase(prop.name, "gap")) {
          if (float val; UIParser::parseFloat(prop.value, val)) {
            panel->setGap(val);
          }
        } else if (Utilities::equalsIgnoreCase(prop.name, "padding")) {
          panel->setPadding(UIParser::parsePadding(prop.value));
        }
      }
    }
  }

  std::shared_ptr<GPUTexture> UIBuilder::loadTexture(const std::string &src,
                                                     SDL_GPUDevice     *device) {
    auto it = m_textureCache.find(src);
    if (it != m_textureCache.end()) {
      m_usedTextures.insert(src);
      return it->second;
    }

    auto data = m_assetLoader.getAsset(src);
    if (data.empty()) {
      FLINT_ENGINE_WARN("[UIBuilder]: texture not found: {}", src);
      return nullptr;
    }

    auto texture = std::make_shared<GPUTexture>();
    if (!texture->loadFromMemory(device, data.data(), data.size())) {
      FLINT_ENGINE_ERROR("[UIBuilder]: failed to load texture: {}", src);
      return nullptr;
    }

    m_textureCache[src] = texture;
    m_usedTextures.insert(src);
    return texture;
  }
}
