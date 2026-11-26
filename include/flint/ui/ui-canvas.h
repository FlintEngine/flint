// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"
#include "flint/ui/ui-types.h"

#include <SDL3/SDL_gpu.h>
#include <SDL3_ttf/SDL_textengine.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Flint {
  struct GpuTextItem;

  class GPURenderer;
  class RenderQueue;

  /**
   * @struct FontKey
   * @brief Internal tracking key used to map a physical font asset instance in memory.
   */
  struct FontKey {
      std::string name; /**< Target typography asset family identifier name string. */
      uint16_t weight;  /**< Numerical font weight parameters (e.g., 400 = Regular, 700 = Bold). */
      uint16_t fontSize = 0; /**< Rasterized point size footprint metric. */

      bool operator==(const FontKey &other) const {
        return name == other.name && weight == other.weight && fontSize == other.fontSize;
      }
  };

  /** @struct FontKeyHash
   * @brief Custom hashing mechanism to facilitate constant-time O(1) font lookups inside
   * associative arrays.
   */
  struct FontKeyHash {
      std::size_t operator()(const FontKey &key) const {
        return std::hash<std::string>()(key.name) ^ (std::hash<uint16_t>()(key.weight) << 8) ^
               (std::hash<uint16_t>()(key.fontSize) << 16);
      }
  };

  /**
   * @struct TextCacheKey
   * @brief Compound lookup key combining text copy with style states to handle discrete GPU text
   * caching.
   */
  struct TextCacheKey {
      std::string text;     /**< The raw character payload copy block. */
      std::string fontName; /**< The assigned typeface family identifier name string. */
      uint16_t    fontSize; /**< Configured raster point calculation size. */
      uint16_t    weight;   /**< Configured typeface rendering weight parameter. */
      Color       color;    /**< Target color channel bitmask profile settings. */

      bool operator==(const TextCacheKey &other) const {
        return text == other.text && fontName == other.fontName && fontSize == other.fontSize &&
               weight == other.weight && color == other.color;
      }
  };

  /** @struct TextCacheKeyHash
   * @brief 64-bit golden ratio hash combiner designed to prevent lookup collisions across active
   * text strings.
   */
  struct TextCacheKeyHash {
      std::size_t operator()(const TextCacheKey &key) const {
        std::size_t seed = 0;

        auto combine = [&seed](std::size_t value) {
          value += 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
          seed ^= value;
        };

        combine(std::hash<std::string>{}(key.text));
        combine(std::hash<std::string>{}(key.fontName));
        combine(std::hash<uint16_t>{}(key.fontSize));
        combine(std::hash<uint16_t>{}(key.weight));

        const uint32_t color = static_cast<uint32_t>(key.color.r) << 24 |
                               static_cast<uint32_t>(key.color.g) << 16 |
                               static_cast<uint32_t>(key.color.b) << 8 |
                               static_cast<uint32_t>(key.color.a);

        combine(std::hash<uint32_t>{}(color));

        return seed;
      }
  };

  /**
   * @class UICanvas
   * @brief Dynamic 2D batching engine processing shape vector geometry and hardware-accelerated
   * text strings.
   * *UICanvas acts as the graphics compositor for the UI layer. It intercepts layout draw
   * commands, pools transient vertex lists into unified buffers to optimize pipeline state swaps,
   * and coordinates a sliding frame cache system that automatically tracks and flushes unreferenced
   * font textures from VRAM.
   */
  class UICanvas {
    public:
      /** @brief Binds the UI renderer subsystem to the master application graphics context layout
       * tree. */
      FLINT_API explicit UICanvas(GPURenderer &renderer);
      FLINT_API ~UICanvas();

      UICanvas(const UICanvas &) = delete;
      UICanvas &operator=(const UICanvas &) = delete;

      FLINT_API void emit(RenderQueue &queue);
      /**
       * @brief Pass 1 of the render loop: Synchronizes local vertex lists down to the physical GPU
       * VRAM.
       * @note Must be called strictly during an open copy command pass before any execution
       * commands are submitted. Maps memory ranges and transfers shape allocations alongside
       * generating new rasterized GpuTextItems.
       */
      FLINT_API void uploadGeometry(SDL_GPUCommandBuffer *cmd);

      /**
       * @brief Pass 2 of the render loop: Binds graphics pipelines and triggers draw execution
       * commands.
       * @warning Must execute within an open active render pass window. Unreferenced text strings
       * are automatically calculated and erased from VRAM at the conclusion of this pass step.
       */
      FLINT_API void flushDrawCalls(SDL_GPURenderPass    *renderPass,
                                    SDL_GPUCommandBuffer *commandBuffer);

      /** @brief Syncs internal display bounding metrics to transform absolute screen pixel bounds
       * cleanly. */
      FLINT_API void setScreenSize(Vec2f size);

      /**
       * @brief Submits a flat quad drawing sequence down to the current active runtime pipeline
       * layer.
       * @param rect Calculated screen space dimension coordinate box tracking the destination
       * boundary.
       * @param color The target uniform tint vector applied to the shape primitive.
       */
      FLINT_API void drawRect(Rect<float> rect, Color color);

      /**
       * @brief Enqueues a string draw command record to be processed during the geometry generation
       * pass.
       * @note The string text layout is processed out of an optimized instance lookup map to
       * prevent redundant generation passes.
       */
      FLINT_API void drawText(std::string text, float x, float y, float fontSize, Color color,
                              std::string fontName = "", uint16_t weight = 400);

      /**
       * @brief Appends a geometric quad textured draw record down to the dynamic vertex batch
       * structure arrays.
       * @param texture Reference mapping straight to the target asset allocation buffer container.
       * @param rect Final spatial destination pixel bounds on the display grid canvas.
       * @param tint Global multiplicative color modifier channel adjustments.
       */
      FLINT_API void drawTexture(const GPUTexture &texture, Rect<float> rect,
                                 Color tint = {255, 255, 255, 255});

      /** @brief Returns the active window coordinates representing the screen boundaries. */
      Vec2f getScreenSize() const {
        return m_screenSize;
      }

      /**
       * @brief Calculates structural spatial dimensions a text block requires before executing
       * layout renders.
       * @note Frequently polled by UINode::measure blocks to evaluate dynamic layout budgeting
       * flows.
       * @return A dimensions vector tracking absolute horizontal and vertical pixel bounds.
       */
      FLINT_API Vec2f measureText(const std::string &text, float fontSize,
                                  const std::string &fontName = "", uint16_t weight = 400);

      FLINT_API float getGlyphCenterOffset(const std::string &text, float fontSize,
                                           const std::string &fontName = "", uint16_t weight = 400);

      /**
       * @brief Registers raw binary TTF font file data into the subsystem memory allocator.
       * @param data Binary stream buffer moving the contents of the file.
       * @param fontName Explicit identification key assigned to track this family grouping.
       * @param weight Specific fallback prioritization code mapped to identify the variant typeface
       * weight.
       */
      FLINT_API bool loadFont(std::vector<char> &&data, const std::string &fontName,
                              uint16_t weight = 400);

      /** @brief Assigns the base default fallback typography name token. */
      void setDefaultFont(const std::string &name) {
        m_defaultFont = name;
      }

      /** @brief Instantly clears local staging arrays, abandoning all un-flushed vector and
       * character draw steps. */
      FLINT_API void discardDrawCalls();

    private:
      /** @struct RectVertex
       * @brief Memory layout mapping absolute coordinates straight to fragment shader inputs.
       */
      struct RectVertex {
          float x, y, u, v;
      };

      /** @struct RectDrawCall
       * @brief Internal draw record mapping tracking boundaries to target textures or solid blocks.
       */
      struct RectDrawCall {
          std::size_t     vertexOffset;
          Color           color;
          SDL_GPUTexture *texture = nullptr;
      };

      /** @struct TextDrawCall
       * @brief Intermediate state tracker mapping string positions prior to final cache analysis
       * passes.
       */
      struct TextDrawCall {
          std::string text;
          float       x, y;
          std::string fontName;
          float       fontSize;
          uint16_t    weight = 400;
          Color       color;
      };

      GPURenderer
           &m_renderer; /**< Reference interface to the core application graphics controller. */
      Vec2f m_screenSize = {1.0f, 1.0f};

      static constexpr std::size_t MAX_RECT_VERTICES =
          6 * 1024; /**< Maximum vector index capacity allocated to a single vertex array storage
                       step. */

      std::vector<RectVertex>
          m_rectVertices; /**< Dynamic array stacking layout primitive shape points. */
      std::vector<RectDrawCall> m_rectDrawCalls; /**< Collection tracking material state batch
                                                    borders across the dynamic array. */
      SDL_GPUBuffer         *m_rectVBO = nullptr;
      SDL_GPUTransferBuffer *m_rectTransfer = nullptr;
      void                   initRectBuffers();
      void                   appendRectVertices(const Rect<float> &rect);

      std::vector<TextDrawCall> m_textDrawCalls;

      SDL_GPUSampler *m_sampler = nullptr;
      SDL_GPUTexture *m_whiteTexture =
          nullptr; /**< Single pixel texture fallback bound to enable regular color rendering loops
                      inside sampling pipelines. */
      void initSharedGpuObjects();

      std::unordered_map<FontKey, TTF_Font *, FontKeyHash>        m_fontCache;
      std::unordered_map<FontKey, std::vector<char>, FontKeyHash> m_fontDataByWeight;
      std::unordered_map<TextCacheKey, std::unique_ptr<GpuTextItem>, TextCacheKeyHash> m_textCache;

      /**
       * @brief Dynamic text sizing lookup scanner that sweeps weights to discover the absolute
       * closest font size variant matching demands.
       * @note Automatically optimizes typeface matching if exact asset specifications drop out of
       * memory bounds during runtime lookup steps.
       */
      TTF_Font   *getFont(const std::string &name, uint16_t fontSize, uint16_t weight = 400);
      std::string m_defaultFont = "default";

      TTF_TextEngine *m_textEngine = nullptr;
  };

}
