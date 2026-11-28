// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/ui/ui-parser.h"

#include "flint/core/log.h"
#include "flint/graphics/types/color.h"
#include "flint/utils/utils.h"

#include <filesystem>
#include <sstream>

namespace Flint {
  bool UIParser::loadFromFile(const std::string &filePath, IAssetLoader *assetLoader) {
    if (!assetLoader) {
      FLINT_ENGINE_ERROR("UI asset loader is null");
      return false;
    }
    tinyxml2::XMLDocument doc;
    if (!assetLoader->hasAsset(filePath)) {
      FLINT_ENGINE_ERROR("File not found: {}", filePath);
      return false;
    }
    const auto &data = assetLoader->getAsset(filePath);
    if (doc.Parse(data.data(), static_cast<int>(data.size())) != tinyxml2::XML_SUCCESS) {
      FLINT_ENGINE_ERROR("Failed to parse UI data: {}", doc.ErrorStr());
      return false;
    }

    auto rootElement = doc.RootElement();
    if (!rootElement) {
      FLINT_ENGINE_ERROR("Failed to get root element");
      return false;
    }
    if (std::string(rootElement->Name()) == "context") {
      Context ctx;
      if (const char *name = rootElement->Attribute("name")) {
        ctx.name = name;
      }
      ctx.rootNode = parseNode(rootElement);
      m_contexts.push_back(ctx);
    }

    auto countNodes = [](auto &self, const Node &node) -> size_t {
      size_t count = 1;
      for (const auto &child : node.children) {
        count += self(self, child);
      }
      return count;
    };

    size_t totalInternalNodes = m_contexts.empty()
                                    ? 0
                                    : countNodes(countNodes, m_contexts.back().rootNode);

    FLINT_ENGINE_DEBUG("UI data loaded from {}", filePath);
    FLINT_ENGINE_DEBUG("Contexts parsed: {}", m_contexts.size());
    FLINT_ENGINE_DEBUG("Total UI Nodes Found inside Context: {}", totalInternalNodes);

    return true;
  }

  UILayoutDirection UIParser::parseLayoutDirection(std::string layoutString) {
    std::transform(layoutString.begin(), layoutString.end(), layoutString.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (layoutString == "vertical") {
      return UILayoutDirection::Vertical;
    }
    if (layoutString == "horizontal") {
      return UILayoutDirection::Horizontal;
    }
    return UILayoutDirection::None;
  }

  UIAlign UIParser::parseAlign(std::string alignString) {
    std::transform(alignString.begin(), alignString.end(), alignString.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (alignString == "left" || alignString == "start") {
      return UIAlign::Start;
    }
    if (alignString == "center") {
      return UIAlign::Center;
    }
    if (alignString == "right" || alignString == "end") {
      return UIAlign::End;
    }
    if (alignString == "stretch") {
      return UIAlign::Stretch;
    }
    return UIAlign::Start;
  }

  UIPadding UIParser::parsePadding(std::string value) {
    std::istringstream ss(value);
    std::vector<float> parts;
    float              v;
    while (ss >> v) {
      parts.push_back(v);
    }

    switch (parts.size()) {
      case 1:
        {
          return {parts[0], parts[0], parts[0], parts[0]};
        }
      case 2:
        {
          return {parts[0], parts[1], parts[0], parts[1]};
        }
      case 3:
        {
          return {parts[0], parts[1], parts[2], parts[1]};
        }
      case 4:
        {
          return {parts[0], parts[1], parts[2], parts[3]};
        }
      default:
        {
          FLINT_ENGINE_WARN("Invalid padding value: '{}'", value);
          return {};
        }
    }
  }

  Color UIParser::parseColor(const std::string &value) {
    std::string trimmed = value;
    Utilities::trim(trimmed);
    if (!trimmed.empty() && trimmed[0] == '#') {
      std::string hex = trimmed.substr(1);
      uint32_t    colorVal;

      try {
        size_t parsed = 0;
        colorVal = std::stoul(hex, &parsed, 16);
        if (parsed != hex.size()) {
          FLINT_ENGINE_WARN("Invalid hex color: '{}'", trimmed);
          return {};
        }

      } catch (...) {
        FLINT_ENGINE_WARN("Invalid hex color: '{}'", trimmed);
        return {};
      }

      if (hex.size() == 3) {
        uint8_t r = ((colorVal >> 8) & 0xF) * 17;
        uint8_t g = ((colorVal >> 4) & 0xF) * 17;
        uint8_t b = ((colorVal >> 0) & 0xF) * 17;
        return {r, g, b, 255};
      }
      if (hex.size() == 6) {
        return {static_cast<uint8_t>((colorVal >> 16) & 0xFF),
                static_cast<uint8_t>((colorVal >> 8) & 0xFF),
                static_cast<uint8_t>((colorVal >> 0) & 0xFF), 255};
      }
      if (hex.size() == 8) {
        return {static_cast<uint8_t>((colorVal >> 24) & 0xFF),
                static_cast<uint8_t>((colorVal >> 16) & 0xFF),
                static_cast<uint8_t>((colorVal >> 8) & 0xFF),
                static_cast<uint8_t>((colorVal >> 0) & 0xFF)};
      }
      FLINT_ENGINE_WARN("Invalid hex color length: '{}'", trimmed);
      return {};
    }

    if (trimmed.rfind("rgb(", 0) == 0) {
      return parseRGBColor(trimmed);
    }
    if (trimmed.rfind("rgba(", 0) == 0) {
      return parseRGBAColor(trimmed);
    }

    for (const auto &[name, color] : preDefinedColors) {
      if (Utilities::equalsIgnoreCase(name, trimmed)) {
        return color;
      }
    }

    FLINT_ENGINE_WARN("Unrecognized color format: '{}'", trimmed);
    return {};
  }

  Color UIParser::parseRGBColor(const std::string &value) {
    std::string inner = value.substr(4);
    if (inner.empty() || inner.back() != ')') {
      FLINT_ENGINE_WARN("Malformed rgb color (missing ')'): '{}'", value);
      return {};
    }
    inner.pop_back();

    std::replace(inner.begin(), inner.end(), ',', ' ');
    std::istringstream ss(inner);

    float r, g, b;
    if (!(ss >> r >> g >> b)) {
      FLINT_ENGINE_WARN("Invalid rgb color: '{}'", value);
      return {};
    }

    return {static_cast<uint8_t>(std::clamp(r, 0.f, 255.f)),
            static_cast<uint8_t>(std::clamp(g, 0.f, 255.f)),
            static_cast<uint8_t>(std::clamp(b, 0.f, 255.f)), 255};
  }

  Color UIParser::parseRGBAColor(const std::string &value) {
    std::string inner = value.substr(5);
    if (inner.empty() || inner.back() != ')') {
      FLINT_ENGINE_WARN("Malformed rgb color (missing ')'): '{}'", value);
      return {};
    }
    inner.pop_back();

    std::replace(inner.begin(), inner.end(), ',', ' ');
    std::istringstream ss(inner);

    float r, g, b, a;
    if (!(ss >> r >> g >> b >> a)) {
      FLINT_ENGINE_WARN("Invalid rgba color: '{}'", value);
      return {};
    }

    return {static_cast<uint8_t>(std::clamp(r, 0.f, 255.f)),
            static_cast<uint8_t>(std::clamp(g, 0.f, 255.f)),
            static_cast<uint8_t>(std::clamp(b, 0.f, 255.f)),
            static_cast<uint8_t>(std::clamp(a, 0.f, 1.f) * 255.f)};
  }

  bool UIParser::parseBool(const std::string &value) {
    std::string trimmed = value;
    Utilities::trim(trimmed);

    if (Utilities::equalsIgnoreCase(trimmed, "true")) {
      return true;
    }
    if (Utilities::equalsIgnoreCase(trimmed, "false")) {
      return false;
    }
    try {
      return std::stoi(trimmed) != 0;
    } catch (...) {
      FLINT_ENGINE_WARN("[UIParser] Invalid bool value: '{}'", value);
      return false;
    }
  }

  bool UIParser::parseFloat(const std::string &inValue, float &outValue) {
    try {
      outValue = std::stof(inValue);
      return true;
    } catch (...) {
      FLINT_ENGINE_ERROR("[UIParser] Failed to parse float: {} is not a number", inValue);
      return false;
    }
  }

  bool UIParser::parseInt(const std::string &inValue, int &outValue) {
    try {
      outValue = std::stoi(inValue);
      return true;
    } catch (...) {
      FLINT_ENGINE_ERROR("[UIParser] Failed to parse integer: {} is not a number", inValue);
      return false;
    }
  }

  const std::vector<Context> &UIParser::getContexts() const {
    return m_contexts;
  }

  Node UIParser::parseNode(tinyxml2::XMLElement *element) {
    Node node;
    node.type = element->Name();

    if (const char *id = element->Attribute("id")) {
      node.id = id;
    }

    for (auto *attr = element->FirstAttribute(); attr; attr = attr->Next()) {
      node.properties.push_back({attr->Name(), attr->Value()});
    }

    std::string accumulatedText;
    auto        trim = [](std::string s) {
      const char *ws = " \t\n\r";
      s.erase(0, s.find_first_not_of(ws));
      s.erase(s.find_last_not_of(ws) + 1);
      return s;
    };
    bool foundChildElement = false;
    for (auto *childNode = element->FirstChild(); childNode; childNode = childNode->NextSibling()) {
      if (auto *text = childNode->ToText()) {
        std::string val = text->Value();
        if (!val.empty() && val.find_first_not_of(" \t\n\r") != std::string::npos) {
          accumulatedText += val;

          if (!foundChildElement) {
            node.textBeforeChildren = true;
          }
        }
      } else if (childNode->ToElement()) {
        foundChildElement = true;
      }
    }

    node.textContent = trim(accumulatedText);

    for (auto *child = element->FirstChildElement(); child; child = child->NextSiblingElement()) {
      if (Utilities::equalsIgnoreCase(child->Name(), "property")) {
        const char *name = child->Attribute("name");
        const char *value = child->Attribute("value");
        if (name) {
          node.properties.push_back({name, value ? value : ""});
        }
        continue;
      }
      node.children.push_back(parseNode(child));
    }

    return node;
  }

  std::string UIParser::resolvePath(const std::string &basePath, const std::string &relativePath) {
    std::filesystem::path baseDir = std::filesystem::path(basePath).parent_path();
    std::filesystem::path resolvedPath = baseDir / relativePath;

    return resolvedPath.generic_string();
  }
}
