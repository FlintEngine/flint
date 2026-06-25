#include "flint/ui/rendering/ui-renderer.h"

#include "flint/graphics/gpu/gpu-tracker.h"
#include "flint/graphics/pipelines/ui-pipeline.h"
#include "flint/graphics/renderer.h"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cstring>
#include <limits>
#include <ranges>

#include <SDL3_ttf/SDL_textengine.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace Flint {
  struct GpuTextItem {
      SDL_GPUDevice         *m_device = nullptr;
      TTF_Text              *m_text = nullptr;
      SDL_GPUBuffer         *m_vbo = nullptr;
      SDL_GPUBuffer         *m_ibo = nullptr;
      SDL_GPUTransferBuffer *m_staging = nullptr;
      std::size_t            m_vboBytes = 0;
      std::size_t            m_iboBytes = 0;
      bool                   m_usedThisFrame = false;

      bool m_prepared = false;
      bool m_uploaded = false;

      GpuTextItem() = default;
      GpuTextItem(const GpuTextItem &) = delete;
      GpuTextItem &operator=(const GpuTextItem &) = delete;

      ~GpuTextItem() {
        if (m_device) {
          if (m_vbo) {
            GPU_RELEASE_BUFFER(m_device, m_vbo);
          }
          if (m_ibo) {
            GPU_RELEASE_BUFFER(m_device, m_ibo);
          }
          if (m_staging) {
            SDL_ReleaseGPUTransferBuffer(m_device, m_staging);
          }
        }
        if (m_text) {
          TTF_DestroyText(m_text);
        }
      }

      bool prepare(SDL_GPUDevice *dev, const char *utf8, TTF_TextEngine *engine, TTF_Font *font,
                   Color color) {
        m_device = dev;

        if (!engine) {
          spdlog::error("GpuTextItem: TTF_CreateGPUTextEngine: {}", SDL_GetError());
          return false;
        }

        m_text = TTF_CreateText(engine, font, utf8, 0);
        if (!m_text) {
          spdlog::error("GpuTextItem: TTF_CreateText: {}", SDL_GetError());
          return false;
        }
        if (!TTF_SetTextColor(m_text, color.r, color.g, color.b, color.a)) {
          spdlog::error("GpuTextItem: TTF_SetTextColor: {}", SDL_GetError());
          return false;
        }
        size_t totalVertices = 0;
        size_t totalIndices = 0;
        for (const auto *s = TTF_GetGPUTextDrawData(m_text); s; s = s->next) {
          totalVertices += s->num_vertices;
          totalIndices += s->num_indices;
        }

        m_vboBytes = sizeof(SDL_FPoint) * 2 * totalVertices;
        m_iboBytes = sizeof(int) * totalIndices;

        SDL_GPUBufferCreateInfo vboInfo = {.usage = SDL_GPU_BUFFERUSAGE_VERTEX,
                                           .size = static_cast<Uint32>(m_vboBytes)};
        m_vbo = SDL_CreateGPUBuffer(m_device, &vboInfo);

        SDL_GPUBufferCreateInfo iboInfo = {.usage = SDL_GPU_BUFFERUSAGE_INDEX,
                                           .size = static_cast<Uint32>(m_iboBytes)};
        m_ibo = SDL_CreateGPUBuffer(m_device, &iboInfo);

        SDL_GPUTransferBufferCreateInfo stgInfo = {
          .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
          .size = static_cast<Uint32>(m_vboBytes + m_iboBytes)};
        m_staging = SDL_CreateGPUTransferBuffer(m_device, &stgInfo);

        if (!m_vbo || !m_ibo || !m_staging) {
          spdlog::error("GpuTextItem: buffer allocation: {}", SDL_GetError());
          return false;
        }

        GPU_TRACK_BUFFER(m_vbo, "UIRenderer text VBO");
        GPU_TRACK_BUFFER(m_ibo, "UIRenderer text IBO");

        void *mapped = SDL_MapGPUTransferBuffer(m_device, m_staging, false);
        if (!mapped) {
          spdlog::error("GpuTextItem: map: {}", SDL_GetError());
          return false;
        }

        int textHeight = 0;
        TTF_GetTextSize(m_text, nullptr, &textHeight);

        auto *vptr = static_cast<uint8_t *>(mapped);
        auto *iptr = static_cast<uint8_t *>(mapped) + m_vboBytes;
        int   indexOffset = 0;

        for (const auto *s = TTF_GetGPUTextDrawData(m_text); s; s = s->next) {
          for (int i = 0; i < s->num_vertices; ++i) {
            SDL_FPoint pos = s->xy[i];
            SDL_FPoint uv = s->uv[i];
            pos.y = static_cast<float>(textHeight) - pos.y;
            memcpy(vptr, &pos, sizeof(SDL_FPoint));
            memcpy(vptr + sizeof(SDL_FPoint), &uv, sizeof(SDL_FPoint));
            vptr += sizeof(SDL_FPoint) * 2;
          }
          for (int i = 0; i < s->num_indices; ++i) {
            int idx = s->indices[i] + indexOffset;
            memcpy(iptr, &idx, sizeof(int));
            iptr += sizeof(int);
          }
          indexOffset += s->num_vertices;
        }

        SDL_UnmapGPUTransferBuffer(m_device, m_staging);

        m_prepared = true;
        m_uploaded = false;
        return true;
      }

      bool upload(SDL_GPUCopyPass *cpy) {
        if (!m_prepared || !m_staging || !m_vbo || !m_ibo) {
          return false;
        }

        SDL_GPUTransferBufferLocation srcV = {m_staging, 0};
        SDL_GPUBufferRegion           dstV = {m_vbo, 0, static_cast<Uint32>(m_vboBytes)};
        SDL_UploadToGPUBuffer(cpy, &srcV, &dstV, true);

        SDL_GPUTransferBufferLocation srcI = {m_staging, static_cast<Uint32>(m_vboBytes)};
        SDL_GPUBufferRegion           dstI = {m_ibo, 0, static_cast<Uint32>(m_iboBytes)};
        SDL_UploadToGPUBuffer(cpy, &srcI, &dstI, true);

        m_uploaded = true;
        return true;
      }

      void draw(SDL_GPURenderPass *rp, SDL_GPUGraphicsPipeline *pipeline,
                SDL_GPUSampler *sampler) const {
        if (!m_text || !m_vbo || !m_ibo) {
          return;
        }

        SDL_BindGPUGraphicsPipeline(rp, pipeline);

        SDL_GPUBufferBinding vbBind = {m_vbo, 0};
        SDL_BindGPUVertexBuffers(rp, 0, &vbBind, 1);

        SDL_GPUBufferBinding ibBind = {m_ibo, 0};
        SDL_BindGPUIndexBuffer(rp, &ibBind, SDL_GPU_INDEXELEMENTSIZE_32BIT);

        Uint32 indexStart = 0;
        for (const auto *s = TTF_GetGPUTextDrawData(m_text); s; s = s->next) {
          SDL_GPUTextureSamplerBinding ts = {s->atlas_texture, sampler};
          SDL_BindGPUFragmentSamplers(rp, 0, &ts, 1);

          SDL_DrawGPUIndexedPrimitives(rp, static_cast<Uint32>(s->num_indices), 1, indexStart, 0,
                                       0);
          indexStart += static_cast<Uint32>(s->num_indices);
        }
      }
  };

  UIRenderer::UIRenderer(GPURenderer &renderer)
    : m_renderer(renderer) {
    m_rectVertices.reserve(MAX_RECT_VERTICES);
    m_rectDrawCalls.reserve(MAX_RECT_VERTICES / 6);
    initRectBuffers();
    initSharedGpuObjects();
  }

  UIRenderer::~UIRenderer() {
    m_textCache.clear();

    if (m_textEngine) {
      TTF_DestroyGPUTextEngine(m_textEngine);
      m_textEngine = nullptr;
    }

    for (auto font : m_fontCache | std::views::values) {
      if (font) {
        TTF_CloseFont(font);
      }
    }
    m_fontCache.clear();
    m_fontDataByWeight.clear();

    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      return;
    }

    if (m_rectVBO) {
      GPU_RELEASE_BUFFER(dev, m_rectVBO);
    }
    if (m_rectTransfer) {
      SDL_ReleaseGPUTransferBuffer(dev, m_rectTransfer);
    }
    if (m_sampler) {
      SDL_ReleaseGPUSampler(dev, m_sampler);
    }
    if (m_whiteTexture) {
      SDL_ReleaseGPUTexture(dev, m_whiteTexture);
    }
  }

  void UIRenderer::initRectBuffers() {
    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      spdlog::error("UIRenderer: null device");
      return;
    }

    constexpr Uint32 vboSize = MAX_RECT_VERTICES * sizeof(RectVertex);

    SDL_GPUBufferCreateInfo vboInfo = {
      .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
      .size = vboSize,
    };
    m_rectVBO = SDL_CreateGPUBuffer(dev, &vboInfo);
    if (!m_rectVBO) {
      spdlog::error("UIRenderer: rect VBO: {}", SDL_GetError());
      return;
    }
    GPU_TRACK_BUFFER(m_rectVBO, "UIRenderer rect VBO");

    SDL_GPUTransferBufferCreateInfo stgInfo = {
      .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
      .size = vboSize,
    };
    m_rectTransfer = SDL_CreateGPUTransferBuffer(dev, &stgInfo);
    if (!m_rectTransfer) {
      spdlog::error("UIRenderer: rect transfer: {}", SDL_GetError());
      GPU_RELEASE_BUFFER(dev, m_rectVBO);
      m_rectVBO = nullptr;
      return;
    }
  }

  void UIRenderer::initSharedGpuObjects() {
    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      return;
    }
    m_textEngine = TTF_CreateGPUTextEngine(dev);
    if (!m_textEngine) {
      spdlog::error("UIRender: TTF_CreateGPUTextEngine: {}", SDL_GetError());
    }

    SDL_GPUSamplerCreateInfo si = {
      .min_filter = SDL_GPU_FILTER_LINEAR,
      .mag_filter = SDL_GPU_FILTER_LINEAR,
      .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
      .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
      .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
      .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
    };
    m_sampler = SDL_CreateGPUSampler(dev, &si);
    if (!m_sampler) {
      spdlog::error("UIRenderer: sampler: {}", SDL_GetError());
      return;
    }

    SDL_GPUTextureCreateInfo ti = {
      .type = SDL_GPU_TEXTURETYPE_2D,
      .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
      .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
      .width = 1,
      .height = 1,
      .layer_count_or_depth = 1,
      .num_levels = 1,
    };
    m_whiteTexture = SDL_CreateGPUTexture(dev, &ti);
    if (!m_whiteTexture) {
      spdlog::error("UIRenderer: white texture: {}", SDL_GetError());
      return;
    }

    SDL_GPUTransferBufferCreateInfo tbInfo = {
      .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
      .size = 4,
    };
    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(dev, &tbInfo);

    if (!tb) {
      spdlog::error("UIRenderer: white texture staging buffer: {}", SDL_GetError());
      SDL_ReleaseGPUTexture(dev, m_whiteTexture);
      m_whiteTexture = nullptr;
      return;
    }
    void *mapped = SDL_MapGPUTransferBuffer(dev, tb, false);
    if (!mapped) {
      spdlog::error("UIRenderer: white texture map: {}", SDL_GetError());
      SDL_ReleaseGPUTransferBuffer(dev, tb);
      SDL_ReleaseGPUTexture(dev, m_whiteTexture);
      m_whiteTexture = nullptr;
      return;
    }
    const unsigned char white[4] = {255, 255, 255, 255};
    memcpy(mapped, white, 4);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (!cmd) {
      spdlog::error("UIRenderer: white texture command buffer: {}", SDL_GetError());
      SDL_ReleaseGPUTransferBuffer(dev, tb);
      SDL_ReleaseGPUTexture(dev, m_whiteTexture);
      m_whiteTexture = nullptr;
      return;
    }
    SDL_GPUCopyPass           *cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo src = {.transfer_buffer = tb};
    SDL_GPUTextureRegion       dst = {.texture = m_whiteTexture, .w = 1, .h = 1, .d = 1};
    SDL_UploadToGPUTexture(cp, &src, &dst, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
  }

  void UIRenderer::setScreenSize(Vec2f screenSize) {
    m_screenSize = screenSize;
  }

  void UIRenderer::appendRectVertices(const Rect<float> &r) {
    const float left = r.position.x;
    const float top = r.position.y;
    const float right = left + r.size.x;
    const float bottom = top + r.size.y;
    m_rectVertices.push_back({left, top, 0.f, 0.f});
    m_rectVertices.push_back({right, top, 1.f, 0.f});
    m_rectVertices.push_back({left, bottom, 0.f, 1.f});
    m_rectVertices.push_back({right, top, 1.f, 0.f});
    m_rectVertices.push_back({right, bottom, 1.f, 1.f});
    m_rectVertices.push_back({left, bottom, 0.f, 1.f});
  }

  void UIRenderer::drawRect(Rect<float> rect, Color color) {
    if (m_rectVertices.size() + 6 > MAX_RECT_VERTICES) {
      spdlog::warn("UIRenderer::drawRect: batch full, call flush more often");
      return;
    }
    const std::size_t offset = m_rectVertices.size();
    appendRectVertices(rect);
    m_rectDrawCalls.push_back({offset, color});
  }

  void UIRenderer::drawText(std::string text, float x, float y, float fontSize, Color color,
                            std::string fontName, uint16_t weight) {
    m_textDrawCalls.push_back({
      std::move(text),
      x,
      y,
      std::move(fontName),
      fontSize,
      weight,
      color,
    });
  }

  void UIRenderer::drawTexture(const GPUTexture &texture, Rect<float> rect, Color tint) {
    if (m_rectVertices.size() + 6 > MAX_RECT_VERTICES) {
      spdlog::warn("UIRenderer::drawTexture: batch full");
      return;
    }
    const std::size_t offset = m_rectVertices.size();
    appendRectVertices(rect);
    m_rectDrawCalls.push_back({offset, tint, texture.getTexture()});
  }

  Vec2f UIRenderer::measureText(const std::string &text, float fontSize,
                                const std::string &fontName, uint16_t weight) {
    const std::string &resolvedName = fontName.empty() ? m_defaultFont : fontName;
    const uint16_t     resolvedFont = static_cast<uint16_t>(std::round(fontSize));
    TTF_Font          *font = getFont(resolvedName, resolvedFont, weight);
    if (!font || text.empty()) {
      return {0.f, 0.f};
    }

    int w = 0, h = 0;
    TTF_GetStringSize(font, text.c_str(), 0, &w, &h);
    return {static_cast<float>(w), static_cast<float>(h)};
  }

  float UIRenderer::getGlyphCenterOffset(const std::string &text, float fontSize,
                                         const std::string &fontName, uint16_t weight) {
    if (text.empty() || !m_textEngine) {
      return 0.f;
    }
    const std::string &resolvedName = fontName.empty() ? m_defaultFont : fontName;
    const uint16_t     resolvedFont = static_cast<uint16_t>(std::round(fontSize));
    TTF_Font          *font = getFont(resolvedName, resolvedFont, weight);
    if (!font) {
      return 0.f;
    }
    TTF_Text *probe = TTF_CreateText(m_textEngine, font, text.c_str(), 0);
    if (!probe) {
      return 0.f;
    }
    int textHeight = 0;
    TTF_GetTextSize(probe, nullptr, &textHeight);

    float minY = std::numeric_limits<float>::max();
    float maxY = std::numeric_limits<float>::lowest();
    for (const auto *s = TTF_GetGPUTextDrawData(probe); s; s = s->next) {
      for (int i = 0; i < s->num_vertices; ++i) {
        const float y = static_cast<float>(textHeight) - s->xy[i].y;
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
      }
    }
    TTF_DestroyText(probe);

    if (maxY < minY) {
      return 0.f;
    }
    return (minY + maxY) * 0.5f - (fontSize - 1.f);
  }

  void UIRenderer::uploadGeometry() {
    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      spdlog::error("UIRenderer::uploadGeometry: null device");
      return;
    }
    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass      *cpy = SDL_BeginGPUCopyPass(cmd);

    if (!m_rectDrawCalls.empty() && m_rectTransfer && m_rectVBO) {
      const Uint32 byteCount = static_cast<Uint32>(m_rectVertices.size() * sizeof(RectVertex));
      if (void *mapped = SDL_MapGPUTransferBuffer(dev, m_rectTransfer, true)) {
        memcpy(mapped, m_rectVertices.data(), byteCount);
        SDL_UnmapGPUTransferBuffer(dev, m_rectTransfer);
        SDL_GPUTransferBufferLocation src = {m_rectTransfer, 0};
        SDL_GPUBufferRegion           dst = {m_rectVBO, 0, byteCount};
        SDL_UploadToGPUBuffer(cpy, &src, &dst, true);
      } else {
        spdlog::error("UIRenderer::uploadGeometry: rect map: {}", SDL_GetError());
        m_rectVertices.clear();
        m_rectDrawCalls.clear();
      }
    }

    for (const auto &call : m_textDrawCalls) {
      const std::string &resolvedName = call.fontName.empty() ? m_defaultFont : call.fontName;
      uint16_t           resolvedFontSize = static_cast<uint16_t>(std::round(call.fontSize));
      TextCacheKey       key{call.text, resolvedName, resolvedFontSize, call.weight, call.color};

      auto it = m_textCache.find(key);
      if (it == m_textCache.end()) {
        TTF_Font *font = getFont(resolvedName, resolvedFontSize, call.weight);
        if (!font) {
          continue;
        }

        auto item = std::make_unique<GpuTextItem>();
        if (item->prepare(dev, call.text.c_str(), m_textEngine, font, call.color)) {
          item->upload(cpy);
          item->m_usedThisFrame = true;
          m_textCache[key] = std::move(item);
        }
      } else {
        it->second->m_usedThisFrame = true;
      }
    }

    SDL_EndGPUCopyPass(cpy);
    SDL_SubmitGPUCommandBuffer(cmd);
  }

  void UIRenderer::flushDrawCalls() {
    SDL_GPURenderPass    *renderPass = m_renderer.getRenderPass();
    SDL_GPUCommandBuffer *commandBuffer = m_renderer.getCommandBuffer();
    if (!renderPass || !commandBuffer) {
      spdlog::error("UIRenderer::flushDrawCalls: no active render pass");
      discardDrawCalls();
      return;
    }

    if (!m_sampler || !m_whiteTexture) {
      spdlog::error("UIRenderer::flushDrawCalls: GPU objects not initialized");
      discardDrawCalls();
      return;
    }

    UIPipeline              &pipeline = m_renderer.getUIPipeline();
    SDL_GPUGraphicsPipeline *rawPipeline = pipeline.getPipeline();

    if (!m_rectDrawCalls.empty() && m_rectVBO) {
      pipeline.bind(renderPass);

      SDL_GPUBufferBinding vbBind = {m_rectVBO, 0};
      SDL_BindGPUVertexBuffers(renderPass, 0, &vbBind, 1);

      auto vertexUniforms = UIPipeline::buildVertexUniforms(m_screenSize.x, m_screenSize.y);
      UIPipeline::setVertexUniforms(commandBuffer, vertexUniforms);

      for (const auto &call : m_rectDrawCalls) {
        SDL_GPUTexture              *tex = call.texture ? call.texture : m_whiteTexture;
        SDL_GPUTextureSamplerBinding binding = {tex, m_sampler};
        SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);

        auto frag = UIPipeline::buildFragmentUniforms(call.color.r / 255.f, call.color.g / 255.f,
                                                      call.color.b / 255.f, call.color.a / 255.f);
        UIPipeline::setFragmentUniforms(commandBuffer, frag);
        SDL_DrawGPUPrimitives(renderPass, 6, 1, static_cast<Uint32>(call.vertexOffset), 0);
      }
    }

    if (rawPipeline) {
      for (const auto &call : m_textDrawCalls) {
        const std::string &resolvedName = call.fontName.empty() ? m_defaultFont : call.fontName;
        uint16_t           resolvedFontSize = static_cast<uint16_t>(std::round(call.fontSize));
        TextCacheKey       key{call.text, resolvedName, resolvedFontSize, call.weight, call.color};

        auto it = m_textCache.find(key);
        if (it == m_textCache.end() || !it->second->m_uploaded) {
          continue;
        }

        auto vertexUniform = UIPipeline::buildVertexUniforms(m_screenSize.x, m_screenSize.y, call.x,
                                                             call.y - (call.fontSize - 1.f));
        UIPipeline::setVertexUniforms(commandBuffer, vertexUniform);

        auto fragmentUniform = UIPipeline::buildFragmentUniforms(
          call.color.r / 255.f, call.color.g / 255.f, call.color.b / 255.f, call.color.a / 255.f);
        UIPipeline::setFragmentUniforms(commandBuffer, fragmentUniform);

        it->second->draw(renderPass, rawPipeline, m_sampler);
      }
    }

    std::erase_if(m_textCache, [](const auto &pair) { return !pair.second->m_usedThisFrame; });
    for (auto &cachedText : m_textCache | std::views::values) {
      cachedText->m_usedThisFrame = false;
    }
    discardDrawCalls();
  }

  void UIRenderer::discardDrawCalls() {
    m_rectVertices.clear();
    m_rectDrawCalls.clear();
    m_textDrawCalls.clear();
  }

  bool UIRenderer::loadFont(std::vector<char> &&data, const std::string &fontName,
                            uint16_t weight) {
    if (data.empty()) {
      return false;
    }

    for (auto it = m_fontCache.begin(); it != m_fontCache.end();) {
      if (it->first.name == fontName && it->first.weight == weight) {
        TTF_CloseFont(it->second);
        it = m_fontCache.erase(it);
      } else {
        ++it;
      }
    }
    std::erase_if(m_textCache, [&](const auto &entry) {
      return entry.first.fontName == fontName && entry.first.weight == weight;
    });

    m_fontDataByWeight[{fontName, weight}] = std::move(data);
    return true;
  }

  TTF_Font *UIRenderer::getFont(const std::string &name, uint16_t fontSize, uint16_t weight) {
    const FontKey key{name, weight, fontSize};

    auto it = m_fontCache.find(key);
    if (it != m_fontCache.end()) {
      return it->second;
    }

    const std::vector<char> *fontData = nullptr;
    int                      bestDiff = INT_MAX;
    for (auto &[fontKey, data] : m_fontDataByWeight) {
      if (fontKey.name != name) {
        continue;
      }

      if (const int diff = std::abs(fontKey.weight - weight); diff < bestDiff) {
        bestDiff = diff;
        fontData = &data;
      }
    }

    if (!fontData || fontData->empty()) {
      spdlog::error("UIRenderer: no font '{}' weight {}", name, weight);
      return nullptr;
    }

    TTF_Font *font = TTF_OpenFontIO(
      SDL_IOFromConstMem(fontData->data(), static_cast<int>(fontData->size())), true, fontSize);

    if (!font) {
      spdlog::error("UIRenderer: TTF_OpenFontIO: {}", SDL_GetError());
      return nullptr;
    }

    m_fontCache[key] = font;
    return font;
  }
}
