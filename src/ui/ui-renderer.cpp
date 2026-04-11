#include "flint/ui/rendering/ui-renderer.h"

#include "flint/core/asset-loader.h"
#include "flint/graphics/gpu/gpu-tracker.h"
#include "flint/graphics/pipelines/ui-pipeline.h"
#include "flint/graphics/renderer.h"

#include <spdlog/spdlog.h>

#include <cstring>

#include <SDL3_ttf/SDL_textengine.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace Flint {

  struct GpuTextItem {
      SDL_GPUDevice         *device = nullptr;
      TTF_TextEngine        *engine = nullptr;
      TTF_Text              *text = nullptr;
      SDL_GPUBuffer         *vbo = nullptr;
      SDL_GPUBuffer         *ibo = nullptr;
      SDL_GPUTransferBuffer *staging = nullptr;
      std::size_t            vboBytes = 0;
      std::size_t            iboBytes = 0;

      GpuTextItem() = default;
      GpuTextItem(const GpuTextItem &) = delete;
      GpuTextItem &operator=(const GpuTextItem &) = delete;

      ~GpuTextItem() {
        if (device) {
          if (vbo) {
            GPU_RELEASE_BUFFER(device, vbo);
          }
          if (ibo) {
            GPU_RELEASE_BUFFER(device, ibo);
          }
          if (staging) {
            SDL_ReleaseGPUTransferBuffer(device, staging);
          }
        }
        if (text) {
          TTF_DestroyText(text);
        }
        if (engine) {
          TTF_DestroyGPUTextEngine(engine);
        }
      }

      bool create(SDL_GPUDevice *dev, const char *utf8, TTF_Font *font, Color color) {
        device = dev;

        engine = TTF_CreateGPUTextEngine(device);
        if (!engine) {
          spdlog::error("GpuTextItem: TTF_CreateGPUTextEngine: {}", SDL_GetError());
          return false;
        }

        text = TTF_CreateText(engine, font, utf8, 0);
        if (!text) {
          spdlog::error("GpuTextItem: TTF_CreateText: {}", SDL_GetError());
          return false;
        }
        text->internal->color = {color.r / 255.f, color.g / 255.f, color.b / 255.f,
                                 color.a / 255.f};

        const TTF_GPUAtlasDrawSequence *seq = TTF_GetGPUTextDrawData(text);
        if (!seq) {
          return true;
        }

        vboBytes = sizeof(SDL_FPoint) * 2 * static_cast<std::size_t>(seq->num_vertices);
        iboBytes = sizeof(int) * static_cast<std::size_t>(seq->num_indices);

        SDL_GPUBufferCreateInfo vboInfo = {
            .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
            .size = static_cast<Uint32>(vboBytes),
        };
        vbo = SDL_CreateGPUBuffer(device, &vboInfo);

        SDL_GPUBufferCreateInfo iboInfo = {
            .usage = SDL_GPU_BUFFERUSAGE_INDEX,
            .size = static_cast<Uint32>(iboBytes),
        };
        ibo = SDL_CreateGPUBuffer(device, &iboInfo);

        SDL_GPUTransferBufferCreateInfo stgInfo = {
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = static_cast<Uint32>(vboBytes + iboBytes),
        };
        staging = SDL_CreateGPUTransferBuffer(device, &stgInfo);

        if (!vbo || !ibo || !staging) {
          spdlog::error("GpuTextItem: buffer allocation: {}", SDL_GetError());
          return false;
        }

        GPU_TRACK_BUFFER(vbo, "UIRenderer text VBO");
        GPU_TRACK_BUFFER(ibo, "UIRenderer text IBO");

        void *mapped = SDL_MapGPUTransferBuffer(device, staging, false);
        if (!mapped) {
          spdlog::error("GpuTextItem: map: {}", SDL_GetError());
          return false;
        }
        int texH = 0;

        // Write interleaved pos+uv into the first vboBytes, then indices after
        auto *ptr = static_cast<uint8_t *>(mapped);
        for (int i = 0; i < seq->num_vertices; ++i) {
          SDL_FPoint pos = seq->xy[i];
          SDL_FPoint uv = seq->uv[i];
          pos.y = static_cast<float>(texH) - pos.y;
          memcpy(ptr, &pos, sizeof(SDL_FPoint));
          memcpy(ptr + sizeof(SDL_FPoint), &uv, sizeof(SDL_FPoint));
          ptr += sizeof(SDL_FPoint) * 2;
        }
        memcpy(ptr, seq->indices, iboBytes);

        SDL_UnmapGPUTransferBuffer(device, staging);

        TTF_GetTextSize(text, nullptr, &texH);

        // Upload on a separate command buffer — render pass may already be open.
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUCopyPass      *cpy = SDL_BeginGPUCopyPass(cmd);

        SDL_GPUTransferBufferLocation srcV = {staging, 0};
        SDL_GPUBufferRegion           dstV = {vbo, 0, static_cast<Uint32>(vboBytes)};
        SDL_UploadToGPUBuffer(cpy, &srcV, &dstV, true);

        SDL_GPUTransferBufferLocation srcI = {staging, static_cast<Uint32>(vboBytes)};
        SDL_GPUBufferRegion           dstI = {ibo, 0, static_cast<Uint32>(iboBytes)};
        SDL_UploadToGPUBuffer(cpy, &srcI, &dstI, true);

        SDL_EndGPUCopyPass(cpy);
        if (!SDL_SubmitGPUCommandBuffer(cmd)) {
          spdlog::error("GpuTextItem: submit: {}", SDL_GetError());
          return false;
        }
        return true;
      }

      void draw(SDL_GPURenderPass *rp, SDL_GPUGraphicsPipeline *pipeline,
                SDL_GPUSampler *sampler) const {
        if (!text || !vbo || !ibo) {
          return;
        }
        const TTF_GPUAtlasDrawSequence *seq = TTF_GetGPUTextDrawData(text);
        if (!seq) {
          return;
        }

        SDL_BindGPUGraphicsPipeline(rp, pipeline);

        SDL_GPUBufferBinding vbBind = {vbo, 0};
        SDL_BindGPUVertexBuffers(rp, 0, &vbBind, 1);

        SDL_GPUBufferBinding ibBind = {ibo, 0};
        SDL_BindGPUIndexBuffer(rp, &ibBind, SDL_GPU_INDEXELEMENTSIZE_32BIT);

        SDL_GPUTextureSamplerBinding ts = {seq->atlas_texture, sampler};
        SDL_BindGPUFragmentSamplers(rp, 0, &ts, 1);

        SDL_DrawGPUIndexedPrimitives(rp, static_cast<Uint32>(iboBytes / sizeof(int)), 1, 0, 0, 0);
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

    for (auto &[size, font] : m_fontCache) {
      TTF_CloseFont(font);
    }
  }

  void UIRenderer::initRectBuffers() {
    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      spdlog::error("UIRenderer: null device");
      return;
    }

    const Uint32 vboSize = static_cast<Uint32>(MAX_RECT_VERTICES * sizeof(RectVertex));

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
    }
  }

  void UIRenderer::initSharedGpuObjects() {
    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    if (!dev) {
      return;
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
    if (tb) {
      void *mapped = SDL_MapGPUTransferBuffer(dev, tb, false);
      if (mapped) {
        const unsigned char white[4] = {255, 255, 255, 255};
        memcpy(mapped, white, 4);
        SDL_UnmapGPUTransferBuffer(dev, tb);
      }
      SDL_GPUCommandBuffer      *cmd = SDL_AcquireGPUCommandBuffer(dev);
      SDL_GPUCopyPass           *cp = SDL_BeginGPUCopyPass(cmd);
      SDL_GPUTextureTransferInfo src = {.transfer_buffer = tb};
      SDL_GPUTextureRegion       dst = {.texture = m_whiteTexture, .w = 1, .h = 1, .d = 1};
      SDL_UploadToGPUTexture(cp, &src, &dst, false);
      SDL_EndGPUCopyPass(cp);
      SDL_SubmitGPUCommandBuffer(cmd);
      SDL_ReleaseGPUTransferBuffer(dev, tb);
    }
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

  void UIRenderer::drawRect(const Rect<float> &rect, const Color &color) {
    if (m_rectVertices.size() + 6 > MAX_RECT_VERTICES) {
      spdlog::warn("UIRenderer::drawRect: batch full, call flush more often");
      return;
    }
    const std::size_t offset = m_rectVertices.size();
    appendRectVertices(rect);
    m_rectDrawCalls.push_back({offset, color});
  }

  void UIRenderer::drawText(const std::string &text, float x, float y, float fontSize,
                            const Color &color) {
    m_textDrawCalls.push_back({text, x, y, fontSize, color});
  }

  void UIRenderer::drawTexture(const GPUTexture &texture, const Rect<float> &rect,
                               const Color &tint) {
    m_textureDrawCalls.push_back({&texture, rect, tint});
  }

  Vec2f UIRenderer::measureText(const std::string &text, float fontSize) {
    TTF_Font *font = getFont(fontSize);
    if (!font || text.empty()) {
      return {0.f, static_cast<float>(TTF_GetFontHeight(font))};
    }

    int w = 0, h = 0;
    TTF_GetStringSize(font, text.c_str(), 0, &w, &h);
    return {static_cast<float>(w), static_cast<float>(h)};
  }

  void UIRenderer::uploadGeometry() const {
    if (m_rectDrawCalls.empty() || !m_rectTransfer || !m_rectVBO) {
      return;
    }

    SDL_GPUDevice *dev = m_renderer.getGPUDevice();
    const Uint32   byteCount = static_cast<Uint32>(m_rectVertices.size() * sizeof(RectVertex));

    void *mapped = SDL_MapGPUTransferBuffer(dev, m_rectTransfer, true);
    if (!mapped) {
      spdlog::error("UIRenderer::uploadGeometry: {}", SDL_GetError());
      return;
    }
    memcpy(mapped, m_rectVertices.data(), byteCount);
    SDL_UnmapGPUTransferBuffer(dev, m_rectTransfer);

    SDL_GPUCommandBuffer         *cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass              *cpy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation src = {m_rectTransfer, 0};
    SDL_GPUBufferRegion           dst = {m_rectVBO, 0, byteCount};
    SDL_UploadToGPUBuffer(cpy, &src, &dst, true);
    SDL_EndGPUCopyPass(cpy);
    SDL_SubmitGPUCommandBuffer(cmd);
  }

  void UIRenderer::flushDrawCalls() {
    SDL_GPURenderPass    *renderPass = m_renderer.getRenderPass();
    SDL_GPUCommandBuffer *commandBuffer = m_renderer.getCommandBuffer();
    if (!renderPass || !commandBuffer) {
      spdlog::error("UIRenderer::flushDrawCalls: no active render pass");
      return;
    }

    if (!m_sampler || !m_whiteTexture) {
      spdlog::error("UIRenderer::flushDrawCalls: GPU objects not initialized");
      return;
    }

    UIPipeline              &pipeline = m_renderer.getUIPipeline();
    SDL_GPUGraphicsPipeline *rawPipeline = pipeline.getPipeline();
    SDL_GPUDevice           *gpuDevice = m_renderer.getGPUDevice();

    if (!m_rectDrawCalls.empty() && m_rectVBO) {
      pipeline.bind(renderPass);

      SDL_GPUBufferBinding vbBind = {m_rectVBO, 0};
      SDL_BindGPUVertexBuffers(renderPass, 0, &vbBind, 1);

      SDL_GPUTextureSamplerBinding textureSample = {m_whiteTexture, m_sampler};
      SDL_BindGPUFragmentSamplers(renderPass, 0, &textureSample, 1);

      auto vertexUniforms = UIPipeline::buildVertexUniforms(m_screenSize.x, m_screenSize.y);
      UIPipeline::setVertexUniforms(commandBuffer, vertexUniforms);

      for (const auto &rectDrawCall : m_rectDrawCalls) {
        auto fragmentUniforms = UIPipeline::buildFragmentUniforms(
            rectDrawCall.color.r / 255.f, rectDrawCall.color.g / 255.f,
            rectDrawCall.color.b / 255.f, rectDrawCall.color.a / 255.f);
        UIPipeline::setFragmentUniforms(commandBuffer, fragmentUniforms);
        SDL_DrawGPUPrimitives(renderPass, 6, 1, static_cast<Uint32>(rectDrawCall.vertexOffset), 0);
      }
    }

    if (rawPipeline) {
      for (const auto &textDrawCall : m_textDrawCalls) {
        TTF_Font *font = getFont(textDrawCall.fontSize);
        if (!font) {
          continue;
        }

        GpuTextItem item;
        if (!item.create(gpuDevice, textDrawCall.text.c_str(), font, textDrawCall.color)) {
          continue;
        }

        auto vertexUniform = UIPipeline::buildVertexUniforms(
            m_screenSize.x, m_screenSize.y, textDrawCall.x,
            textDrawCall.y - (textDrawCall.fontSize - 1.f));
        UIPipeline::setVertexUniforms(commandBuffer, vertexUniform);

        auto fragmentUniform = UIPipeline::buildFragmentUniforms(
            textDrawCall.color.r / 255.f, textDrawCall.color.g / 255.f,
            textDrawCall.color.b / 255.f, textDrawCall.color.a / 255.f);
        UIPipeline::setFragmentUniforms(commandBuffer, fragmentUniform);

        item.draw(renderPass, rawPipeline, m_sampler);
      }
    }

    if (rawPipeline && !m_textureDrawCalls.empty()) {
      for (const auto &textureDrawCall : m_textureDrawCalls) {
        if (!textureDrawCall.texture || !textureDrawCall.texture->getTexture()) {
          continue;
        }

        const float left = textureDrawCall.rect.position.x;
        const float top = textureDrawCall.rect.position.y;
        const float right = left + textureDrawCall.rect.size.x;
        const float bottom = top + textureDrawCall.rect.size.y;

        const RectVertex verts[6] = {
            { left,    top, 0.f, 0.f},
            {right,    top, 1.f, 0.f},
            { left, bottom, 0.f, 1.f},
            {right,    top, 1.f, 0.f},
            {right, bottom, 1.f, 1.f},
            { left, bottom, 0.f, 1.f},
        };

        SDL_GPUTransferBufferCreateInfo stgInfo = {
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = sizeof(verts),
        };
        SDL_GPUTransferBuffer *stg = SDL_CreateGPUTransferBuffer(gpuDevice, &stgInfo);
        if (!stg) {
          continue;
        }

        if (void *m = SDL_MapGPUTransferBuffer(gpuDevice, stg, false)) {
          memcpy(m, verts, sizeof(verts));
          SDL_UnmapGPUTransferBuffer(gpuDevice, stg);
        }

        SDL_GPUBufferCreateInfo vboInfo = {
            .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
            .size = sizeof(verts),
        };
        SDL_GPUBuffer *vbo = SDL_CreateGPUBuffer(gpuDevice, &vboInfo);
        if (!vbo) {
          SDL_ReleaseGPUTransferBuffer(gpuDevice, stg);
          continue;
        }

        SDL_GPUCommandBuffer         *uploadCmd = SDL_AcquireGPUCommandBuffer(gpuDevice);
        SDL_GPUCopyPass              *copyPass = SDL_BeginGPUCopyPass(uploadCmd);
        SDL_GPUTransferBufferLocation src = {stg, 0};
        SDL_GPUBufferRegion           dst = {vbo, 0, sizeof(verts)};
        SDL_UploadToGPUBuffer(copyPass, &src, &dst, false);
        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(uploadCmd);
        SDL_ReleaseGPUTransferBuffer(gpuDevice, stg);

        pipeline.bind(renderPass);

        SDL_GPUBufferBinding vbBind = {vbo, 0};
        SDL_BindGPUVertexBuffers(renderPass, 0, &vbBind, 1);

        SDL_GPUTextureSamplerBinding textureSampler = {textureDrawCall.texture->getTexture(),
                                                       m_sampler};
        SDL_BindGPUFragmentSamplers(renderPass, 0, &textureSampler, 1);

        auto vertexUniforms = UIPipeline::buildVertexUniforms(m_screenSize.x, m_screenSize.y);
        UIPipeline::setVertexUniforms(commandBuffer, vertexUniforms);
        auto fragmentUniform = UIPipeline::buildFragmentUniforms(
            textureDrawCall.tint.r / 255.f, textureDrawCall.tint.g / 255.f,
            textureDrawCall.tint.b / 255.f, textureDrawCall.tint.a / 255.f);
        UIPipeline::setFragmentUniforms(commandBuffer, fragmentUniform);

        SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);

        GPU_RELEASE_BUFFER(gpuDevice, vbo);
      }
    }

    m_rectVertices.clear();
    m_rectDrawCalls.clear();
    m_textDrawCalls.clear();
    m_textureDrawCalls.clear();
  }

  bool UIRenderer::loadFontData() {
    if (!m_fontData.empty()) {
      return true;
    }
    IAssetLoader     &loader = m_renderer.getAssetLoader();
    const std::string path = "fonts/PressStart2P-Regular.ttf";
    if (!loader.hasAsset(path)) {
      spdlog::error("UIRenderer: font not found: {}", path);
      return false;
    }
    m_fontData = loader.getAsset(path);
    return !m_fontData.empty();
  }

  TTF_Font *UIRenderer::getFont(float fontSize) {
    auto it = m_fontCache.find(fontSize);
    if (it != m_fontCache.end()) {
      return it->second;
    }

    if (!loadFontData()) {
      return nullptr;
    }

    TTF_Font *font = TTF_OpenFontIO(
        SDL_IOFromConstMem(m_fontData.data(), static_cast<int>(m_fontData.size())), false,
        fontSize);

    if (!font) {
      spdlog::error("UIRenderer: TTF_OpenFontIO size={}: {}", fontSize, SDL_GetError());
      return nullptr;
    }
    m_fontCache[fontSize] = font;
    return font;
  }

}
