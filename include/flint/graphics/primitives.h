#pragma once
#include "drawable.h"

#include <vector>

#include <flint/math/types.h>
#include <flint/window/IWindow.h>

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
      SDL_GPUPrimitiveType getSDLPrimitiveType() const {
        switch (m_type) {
          case PrimitiveType::Points:
            return SDL_GPU_PRIMITIVETYPE_POINTLIST;
          case PrimitiveType::Lines:
            return SDL_GPU_PRIMITIVETYPE_LINELIST;
          case PrimitiveType::LineStrip:
            return SDL_GPU_PRIMITIVETYPE_LINESTRIP;
          default:
            return SDL_GPU_PRIMITIVETYPE_LINELIST;
        }
      }

      /**
       * @brief Transform vertices to NDC and cache them for GPU upload.
       *
       * Converts each vertex from world space to NDC using @p cameraView and
       * writes the result into the internal GPULineVertex cache.  The renderer
       * calls getTransformedData() / getTransformedSize() after this to upload.
       *
       * @param renderPass  Unused by this implementation; present for interface conformance.
       * @param commandBuffer Unused by this implementation.
       * @param cameraView  World-space rectangle defining the visible area.
       */
      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                const FloatRect &cameraView) const override {
        if (m_vertices.empty()) {
          return;
        }

        m_transformedVerts.resize(m_vertices.size());
        for (size_t i = 0; i < m_vertices.size(); ++i) {
          float ndcX = 2.0f * (m_vertices[i].position.x - cameraView.position.x) /
                           cameraView.size.x -
                       1.0f;
          float ndcY = -2.0f * (m_vertices[i].position.y - cameraView.position.y) /
                           cameraView.size.y +
                       1.0f;

          m_transformedVerts[i].pos[0] = ndcX;
          m_transformedVerts[i].pos[1] = ndcY;
          m_transformedVerts[i].color[0] = m_vertices[i].color.r / 255.f;
          m_transformedVerts[i].color[1] = m_vertices[i].color.g / 255.f;
          m_transformedVerts[i].color[2] = m_vertices[i].color.b / 255.f;
          m_transformedVerts[i].color[3] = m_vertices[i].color.a / 255.f;
        }
      }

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
  };
}