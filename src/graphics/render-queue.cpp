#include "flint/graphics/render-queue.h"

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

  void RenderQueue::quad(GPUTexture *texture, const FloatRect &dst, const FloatRect &srcUV,
                         Color tint, float rotation, Vec2f origin) {
    static bool warned = false;
    warnOnce(warned, "quad");
  }

  void RenderQueue::solidQuad(const FloatRect &dst, Color tint, float rotation, Vec2f origin) {
    static bool warned = false;
    warnOnce(warned, "solidQuad");
  }

  void RenderQueue::circle(Vec2f center, float radius, Color tint) {
    static bool warned = false;
    warnOnce(warned, "circle");
  }

  void RenderQueue::lines(std::span<const Vertex> verts, PrimitiveType type) {
    static bool warned = false;
    warnOnce(warned, "lines");
  }

  void RenderQueue::custom(CustomDrawFn fn) {
    static bool warned = false;
    warnOnce(warned, "custom");
  }

  void RenderQueue::finish() {
  }
}
