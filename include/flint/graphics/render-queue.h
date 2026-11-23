// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"
#include "flint/graphics/types/custom-draw-fn.h"
#include "flint/graphics/types/primitive-types.h"
#include "flint/math/types.h"

#include <span>

namespace Flint {
  class GPUTexture;
  struct FrameData;

  /**
   * @class RenderQueue
   * @brief Batches drawables into sorted geometry, primitive, and custom execution passes for
   * GPURenderer.
   *
   * @note A RenderQueue is created for one frame-construction phase and borrows
   *       its FrameData and camera view for that phase only.
   *
   * @warning Texture and sampler resources referenced by emitted work must remain
   *          valid until the frame's GPU commands have completed.
   *
   * @see Drawable::emit
   * @see GPURenderer::draw
   */
  class RenderQueue {
    public:
      /**
       * @brief Construct a render queue bound to a specific frame stage and camera view.
       *
       * @param frame Destination frame data storage. Must remain valid for the duration of this
       * queue's construction phase.
       * @param cameraView Active camera view rectangle used for coordinate transforms.
       */
      explicit RenderQueue(FrameData &frame, const FloatRect &cameraView)
        : m_frame(frame),
          m_cameraView(cameraView) {
      }

      /**
       * @brief Defer a resource upload operation to execute prior to render pass submission.
       *
       * Callbacks are batched and invoked during the frame's pre-render transfer
       * phase before any draw commands in this queue are issued.
       *
       * @param fn Callback executing GPU buffer or texture upload operations.
       */
      FLINT_API void deferUpload(UploadCallbackFn fn);

      /**
       * @brief Emit a textured world-space quad into the ordered geometry stream.
       *
       * Consecutive quads using the same texture and sampler may share one indexed
       * draw run. Geometry is never reordered solely to improve batching.
       *
       * @param texture Non-owning GPUTexture pointer. Must be valid and contain a
       *                usable GPU texture through frame execution.
       * @param dst Destination rectangle in world-space units.
       * @param srcUV Normalized texture rectangle; values are expected in [0, 1].
       * @param tint RGBA color multiplied with the sampled texture.
       * @param rotation Clockwise rotation in radians.
       * @param origin Rotation pivot measured from dst position in world-space units.
       *
       * @note The queue copies the generated vertex data immediately; it does not
       *       retain references to dst or srcUV.
       * @warning The destination position is not automatically adjusted for origin.
       *          Higher-level callers such as Sprite perform that adjustment before
       *          calling this method.
       */
      FLINT_API void quad(GPUTexture *texture, const FloatRect &dst, const FloatRect &srcUV,
                          Color tint, float rotation = 0.f, Vec2f origin = {0.f, 0.f});
      /**
       * @brief Emit an untextured, solid-colored world-space quad.
       * @param dst Destination rectangle in world-space units.
       * @param tint Solid RGBA color assigned to vertices.
       * @param rotation Clockwise rotation in radians
       * @param origin Rotation pivot measured from dst position in world-space units.
       */
      FLINT_API void solidQuad(const FloatRect &dst, Color tint, float rotation = 0.f,
                               Vec2f origin = {0.f, 0.f});
      /**
       * @brief Emit a circular or ring-shape primitive.
       *
       * Generates a bounding quad configured for procedural or textured circle rendering.
       *
       * @param texture Optional texture mapped across circle bounds. May be nullptr.
       * @param center World-space center point of the circle.
       * @param radius Outer radius in world-space units.
       * @param tint RGBA color tint applied to the circle.
       * @param rotation Clockwise rotation in radians.
       * @param innerRadius innerRadius Inner cutout radius in world-space units. A value of 0.f
       * produces a filled circle; values greater than 0.f produce a hollow ring.
       *
       */
      FLINT_API void circle(GPUTexture *texture, Vec2f center, float radius, Color tint,
                            float rotation = 0.f, float innerRadius = 0.f);

      /**
       * @brief Emit world-space colored point or line primitives.
       *
       * Vertex positions are transformed to normalized device coordinates using the
       * camera view associated with this queue.
       *
       * @param verts Vertices copied into the current frame's line stream.
       * @param type Topology used to interpret the supplied vertices.
       *
       * @note Consecutive point or independent-line submissions with matching
       *       topology may share a draw run.
       * @warning Separate LineStrip submissions intentionally remain separate;
       *          combining them would introduce a segment between unrelated strips.
       */
      FLINT_API void lines(std::span<const PrimitiveVertex> verts, PrimitiveType type);

      /**
       * @brief Enqueue a custom rendering callback directly into the execution stream.
       *
       * Custom GPU commands execute in the exact submission sequence relative to
       * surrounding draw commands. Invoking this breaks active batch runs.
       *
       * @param fn Callback receiving active command buffer handles at render time.
       */
      FLINT_API void custom(CustomDrawFn fn);

      /**
       * @brief Get the active camera view rectangle bound to this queue.
       *
       * @return FloatRect Camera bounds in world-space units.
       */
      FloatRect getCameraView() const {
        return m_cameraView;
      }

    private:
      FrameData       &m_frame;       ///< Reference to destination frame storage.
      const FloatRect &m_cameraView;  ///< Reference to active camera transform bounds.

      void pushQuad(SDL_GPUTexture *texture, SDL_GPUSampler *sampler, const FloatRect &dst,
                    const FloatRect &srcUV, Color tint, float rotation, Vec2f origin,
                    Vec2f shapeParams = {0.f, 0.f});
  };
}
