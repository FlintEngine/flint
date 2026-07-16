#include "flint/graphics/render-queue.h"

#include "frame-data.h"

#include "flint/graphics/gpu/gpu-texture.h"

#include <spdlog/spdlog.h>

namespace Flint {
  namespace {

    void warnOnce(bool &flag, const char *what) {
      if (!flag) {
        spdlog::warn("RenderQueue::{} called but not implemented yet (step 1)", what);
        flag = true;
      }
    }

    SDL_GPUPrimitiveType toSDLPrimitive(PrimitiveType t) {
      switch (t) {
        case PrimitiveType::Points:
          return SDL_GPU_PRIMITIVETYPE_POINTLIST;
        case PrimitiveType::Lines:
          return SDL_GPU_PRIMITIVETYPE_LINELIST;
        case PrimitiveType::LineStrip:
          return SDL_GPU_PRIMITIVETYPE_LINESTRIP;
      }
      return SDL_GPU_PRIMITIVETYPE_LINELIST;
    }
  }

  void RenderQueue::pushQuad(SDL_GPUTexture *texture, SDL_GPUSampler *sampler, const FloatRect &dst,
                             const FloatRect &srcUV, Color tint, float rotation, Vec2f origin,
                             Vec2f shapeParams) {
    if (!texture) {
      static bool warned = false;
      warnOnce(warned, "quad(null texture) — skipped");
      return;
    }

    SDL_GPUTexture *gpuTexture = texture;

    const float left = dst.position.x, top = dst.position.y;
    const float right = left + dst.size.x, bottom = top + dst.size.y;
    Vec2f       corners[4] = {
        { left,    top},
        {right,    top},
        { left, bottom},
        {right, bottom}
    };

    if (rotation != 0.0f) {
      const float c = std::cos(rotation);
      const float s = std::sin(rotation);
      const Vec2f pivot{dst.position.x + origin.x, dst.position.y + origin.y};
      for (Vec2f &corner : corners) {
        const float lx = corner.x - pivot.x;
        const float ly = corner.y - pivot.y;
        corner.x = pivot.x + lx * c - ly * s;
        corner.y = pivot.y + lx * s + ly * c;
      }
    }
    const float uLeft = srcUV.position.x, uTop = srcUV.position.y;
    const float uRight = uLeft + srcUV.size.x, uBottom = uTop + srcUV.size.y;
    Vec2f       uvs[4] = {
        { uLeft,    uTop},
        {uRight,    uTop},
        { uLeft, uBottom},
        {uRight, uBottom}
    };

    auto &frame = m_frame;

    const uint32_t base = static_cast<uint32_t>(frame.geoVerts.size());
    const uint32_t firstIdx = static_cast<uint32_t>(frame.geoIndices.size());
    for (int i = 0; i < 4; i++) {
      frame.geoVerts.push_back({corners[i], uvs[i], tint, shapeParams});
    }

    for (uint32_t i : {base, base + 1, base + 2, base + 2, base + 1, base + 3}) {
      frame.geoIndices.push_back(i);
    }

    if (!frame.runs.empty() && frame.runs.back().kind == FrameData::Run::Kind::Geometry &&
        frame.runs.back().texture == gpuTexture && frame.runs.back().sampler == sampler) {
      frame.runs.back().indexCount += 6;
    } else {
      FrameData::Run run{};
      run.kind = FrameData::Run::Kind::Geometry;
      run.texture = gpuTexture;
      run.sampler = sampler;
      run.firstIndex = firstIdx;
      run.indexCount = 6;
      frame.runs.push_back(run);
    }
  }

  void RenderQueue::deferUpload(UploadCallbackFn fn) {
    if (!fn) {
      return;
    }
    m_frame.uploadCallbacks.push_back(std::move(fn));
  }

  void RenderQueue::quad(GPUTexture *texture, const FloatRect &dst, const FloatRect &srcUV,
                         Color tint, float rotation, Vec2f origin) {
    if (!texture || !texture->getTexture()) {
      static bool warned = false;
      warnOnce(warned, "quad(null texture) — skipped");
      return;
    }
    pushQuad(texture->getTexture(), texture->getSampler(), dst, srcUV, tint, rotation, origin);
  }

  void RenderQueue::solidQuad(const FloatRect &dst, Color tint, float rotation, Vec2f origin) {
    pushQuad(m_frame.whiteTexture, m_frame.whiteSampler, dst,
             {
                 {0, 0},
                 {1, 1}
    },
             tint, rotation, origin);
  }

  void RenderQueue::circle(GPUTexture *texture, Vec2f center, float radius, Color tint,
                           float rotation, float innerRadius) {
    if (radius <= 0.f || tint.a == 0) {
      return;
    }
    const FloatRect dst{
        {center.x - radius, center.y - radius},
        {     radius * 2.f,      radius * 2.f}
    };

    SDL_GPUTexture *tex = m_frame.whiteTexture;
    SDL_GPUSampler *samp = m_frame.whiteSampler;
    if (texture && texture->getTexture() && texture->getSampler()) {
      tex = texture->getTexture();
      samp = texture->getSampler();
    }

    pushQuad(tex, samp, dst,
             {
                 {0, 0},
                 {1, 1}
    },
             tint, rotation, {radius, radius}, {radius, innerRadius});
  }

  void RenderQueue::lines(std::span<const PrimitiveVertex> verts, PrimitiveType type) {
    if (verts.empty()) {
      return;
    }

    const SDL_GPUPrimitiveType sdlType = toSDLPrimitive(type);
    const uint32_t             firstVertex = static_cast<uint32_t>(m_frame.lineVerts.size());

    for (const PrimitiveVertex &vert : verts) {
      GPULineVertex lineVertex{};
      lineVertex.pos[0] = 2.0f * (vert.position.x - m_cameraView.position.x) / m_cameraView.size.x -
                          1.0f;
      lineVertex.pos[1] = -2.0f * (vert.position.y - m_cameraView.position.y) /
                              m_cameraView.size.y +
                          1.0f;
      lineVertex.color[0] = vert.color.r / 255.f;
      lineVertex.color[1] = vert.color.g / 255.f;
      lineVertex.color[2] = vert.color.b / 255.f;
      lineVertex.color[3] = vert.color.a / 255.f;
      m_frame.lineVerts.push_back(lineVertex);
    }

    const uint32_t count = static_cast<uint32_t>(verts.size());

    if (!m_frame.runs.empty() && m_frame.runs.back().kind == FrameData::Run::Kind::Lines &&
        m_frame.runs.back().primitiveType == sdlType && type != PrimitiveType::LineStrip) {
      m_frame.runs.back().vertexCount += count;
    } else {
      FrameData::Run run{};
      run.kind = FrameData::Run::Kind::Lines;
      run.primitiveType = sdlType;
      run.firstVertex = firstVertex;
      run.vertexCount = count;
      m_frame.runs.push_back(run);
    }
  }

  void RenderQueue::custom(CustomDrawFn fn) {
    if (!fn) {
      return;
    }
    FrameData::Run run{};
    run.kind = FrameData::Run::Kind::Custom;
    run.customFn = std::move(fn);
    m_frame.runs.push_back(std::move(run));
  }

  void RenderQueue::finish() {
  }
}