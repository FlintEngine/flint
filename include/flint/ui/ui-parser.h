#pragma once
#include "flint/core/asset-loader.h"
#include "flint/graphics/color.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "tinyxml2.h"
#include "ui-types.h"

#include <string>
#include <vector>

namespace Flint {

  struct Property {
      std::string name;
      std::string value;
  };

  struct Node {
      std::string           name;
      std::string           id;
      std::string           type;
      std::vector<Property> properties;
      std::vector<Node>     children;
      std::string           textContent;
      bool                  textBeforeChildren = false;
  };

  struct Context {
      std::string name;
      Node        rootNode;
  };

  class UIParser {
    public:
      bool loadFromFile(const std::string &mapData, IAssetLoader *assetsLoader);
      const std::vector<Context>  &getContexts() const;
      const std::vector<Node>     &getNodes() const;
      const std::vector<Property> &getProperties() const;

      static UILayoutDirection parseLayoutDirection(std::string alignString);

      static UIAlign parseAlign(std::string alignString);

      static UIPadding parsePadding(std::string value);

      static Color parseColor(const std::string &value);

      static GPUTexture *parseTexture(std::string value);

    private:
      std::vector<Context>  m_contexts;
      std::vector<Node>     m_nodes;
      std::vector<Property> m_properties;

      Node parseNode(tinyxml2::XMLElement *nodeElement);
      void parseProperties(tinyxml2::XMLElement *nodeElement);

      static Color parseRGBColor(const std::string &value);
      static Color parseRGBAColor(const std::string &value);

      std::string resolvePath(const std::string &basePath, const std::string &relativePath);

      static constexpr std::pair<const char *, Color> preDefinedColors[] = {
        {      "white",       Colors::white},
        {      "black",       Colors::black},
        {        "red",         Colors::red},
        {      "green",       Colors::green},
        {       "blue",        Colors::blue},
        {     "yellow",      Colors::yellow},
        {       "cyan",        Colors::cyan},
        {    "magenta",     Colors::magenta},
        {"transparent", Colors::transparent}
      };
  };
}