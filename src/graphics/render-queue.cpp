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
    static bool warned = false;
    warnOnce(warned, "lines");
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