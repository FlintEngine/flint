#pragma once

#include "flint/graphics/color.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/math/types.h"
#include "flint/ui/ui-types.h"

#include <string>
#include <unordered_map>
#include <vector>

#include <SDL3/SDL_gpu.h>
#include <SDL3_ttf/SDL_textengine.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace Flint {

  class GPURenderer;

  class UIRenderer {
    public:
      explicit UIRenderer(GPURenderer &renderer);
      ~UIRenderer();

      UIRenderer(const UIRenderer &) = delete;
      UIRenderer &operator=(const UIRenderer &) = delete;

      void uploadGeometry() const;
      void flushDrawCalls();
      void setScreenSize(Vec2f size);

      void drawRect(const Rect<float> &rect, const Color &color);
      void drawText(const std::string &text, float x, float y, float fontSize, const Color &color);
      void drawTexture(const GPUTexture &texture, const Rect<float> &rect,
                       const Color &tint = {255, 255, 255, 255});

      Vec2f getScreenSize() const {
        return m_screenSize;
      }

      Vec2f measureText(const std::string &text, float fontSize);

      bool loadFontData(std::vector<char> data);

    private:
      struct RectVertex {
          float x, y, u, v;
      };

      struct RectDrawCall {
          std::size_t vertexOffset;
          Color       color;
      };

      struct TextDrawCall {
          std::string text;
          float       x, y, fontSize;
          Color       color;
      };

      struct TextureDrawCall {
          const GPUTexture *texture;
          Rect<float>       rect;
          Color             tint = {255, 255, 255, 255};
      };

      GPURenderer &m_renderer;
      Vec2f        m_screenSize = {1.0f, 1.0f};

      static constexpr std::size_t MAX_RECT_VERTICES = 6 * 1024;

      std::vector<RectVertex>   m_rectVertices;
      std::vector<RectDrawCall> m_rectDrawCalls;
      SDL_GPUBuffer            *m_rectVBO = nullptr;
      SDL_GPUTransferBuffer    *m_rectTransfer = nullptr;

      void initRectBuffers();
      void appendRectVertices(const Rect<float> &rect);

      std::vector<TextDrawCall>    m_textDrawCalls;
      std::vector<TextureDrawCall> m_textureDrawCalls;

      SDL_GPUSampler *m_sampler = nullptr;
      SDL_GPUTexture *m_whiteTexture = nullptr;

      void initSharedGpuObjects();

      std::unordered_map<float, TTF_Font *> m_fontCache;
      std::vector<char>                     m_fontData;

      TTF_Font *getFont(float fontSize);
  };

}
