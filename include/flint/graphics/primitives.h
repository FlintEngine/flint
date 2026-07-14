#pragma once
#include "flint/graphics/drawable.h"
#include "flint/graphics/renderer.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

#include <vector>

namespace Flint {
  /**
   * @brief Primitive topology type used by PrimitiveArray.
   */
  enum class PrimitiveType {
    Points,   /**< Each vertex is an independent point. */
    Lines,    /**< Vertices are paired as independent line segments. */
    LineStrip /**< Vertices form a connected polyline. */
  };

  /**
   * @brief A single vertex with a 2-D position and an RGBA color.
   */
  struct Vertex {
      Vec2f position;
      Color color;
  };

  /**
   * @brief A CPU-side collection of colored 2-D vertices that can be drawn as primitives.
   *
   * Vertices are specified in world space.  On draw(), they are transformed to
   * NDC using the supplied camera view rect and cached in a GPU-ready format.
   * The PrimitivePipeline is responsible for uploading the transformed data and
   * selecting the correct primitive type.
   */
  class PrimitiveArray : public Drawable {
    public:
      PrimitiveArray() = default;

      /**
       * @brief Construct a PrimitiveArray with the given topology.
       *
       * @param type Primitive topology (Points, Lines, or LineStrip).
       */
      PrimitiveArray(PrimitiveType type)
        : m_type(type) {
      }

      ~PrimitiveArray() override;

      /**
       * @brief Change the primitive topology.
       *
       * @param type New topology.
       */
      void setPrimitiveType(PrimitiveType type) {
        m_type = type;
      }

      /**
       * @brief Associate a GPU device (required before draw() is called by the renderer).
       *
       * @param device SDL GPU device.
       */
      void init(SDL_GPUDevice *device) {
        m_device = device;
      }

      /**
       * @brief Resize the vertex array to @p count entries.
       *
       * New entries are value-initialized.
       *
       * @param count Desired number of vertices.
       */
      void resize(std::size_t count) {
        m_vertices.resize(count);
      }

      /**
       * @brief Return the current number of vertices.
       */
      std::size_t size() const {
        return m_vertices.size();
      }

      /** @brief Non-const element access. */
      Vertex &operator[](std::size_t i) {
        return m_vertices[i];
      }

      /** @brief Const element access. */
      const Vertex &operator[](std::size_t i) const {
        return m_vertices[i];
      }

      /**
       * @brief Map the engine PrimitiveType to the corresponding SDL GPU primitive type.
       *
       * @return SDL_GPUPrimitiveType suitable for pipeline binding.
       */
      SDL_GPUPrimitiveType getSDLPrimitiveType() const;

      /**
       * @brief Transform vertices to NDC and emit the draw call.
       *
       * Vertices are converted from world space to NDC using @p cameraView, cached
       * in the internal GPULineVertex buffer, and the GPU vertex buffer is bound
       * before recording the draw into @p renderPass via @p commandBuffer.
       *
       * @param renderPass  Render pass that receives the draw commands.
       * @param commandBuffer Command buffer used to record the draw operations.
       * @param cameraView  World-space rectangle defining the visible area.
       */
      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                const FloatRect &cameraView) const override;

      void prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const override;

      /**
       * @brief Transform vertices and upload them to the GPU.
       *
       * Called by GPURenderer::draw() before the render pass opens, so opening
       * a copy pass here is safe.  Do not call this while a render pass is active.
       *
       * @param commandBuffer  The frame's command buffer (no render pass open).
       * @param cameraView     World-space camera rect used for NDC transform.
       */
      void preUpload(SDL_GPUCommandBuffer *commandBuffer,
                     const FloatRect      &cameraView) const override;

      /**
       * @brief Return a pointer to the most recently transformed vertex data.
       *
       * Valid after the last call to draw().
       */
      const void *getTransformedData() const {
        return m_transformedVerts.data();
      }

      /**
       * @brief Return the byte size of the transformed vertex buffer.
       */
      size_t getTransformedSize() const {
        return m_transformedVerts.size() * sizeof(GPULineVertex);
      }

      /**
       * @brief Return the number of transformed vertices ready for upload.
       */
      size_t getVertexCount() const {
        return m_transformedVerts.size();
      }

    private:
      /**
       * @brief GPU-ready vertex layout: 2 floats position + 4 floats RGBA color.
       */
      struct GPULineVertex {
          float pos[2];
          float color[4];
      };

      PrimitiveType       m_type;
      std::vector<Vertex> m_vertices;
      SDL_GPUDevice      *m_device = nullptr;

      mutable std::vector<GPULineVertex> m_transformedVerts;

      mutable SDL_GPUBuffer *m_vertexBuffer = nullptr;
      mutable Uint32         m_vertexBufferSize = 0;
  };
}