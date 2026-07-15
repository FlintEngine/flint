#include "flint/graphics/primitives.h"

#include "flint/graphics/render-queue.h"

namespace Flint {
  SDL_GPUPrimitiveType PrimitiveArray::getSDLPrimitiveType() const {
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

  PrimitiveArray::~PrimitiveArray() {
    if (m_vertexBuffer) {
      GPU_RELEASE_BUFFER(m_device, m_vertexBuffer);
      m_vertexBuffer = nullptr;
    }
  }

  void PrimitiveArray::preUpload(SDL_GPUCommandBuffer *commandBuffer,
                                 const FloatRect      &cameraView) const {
    if (m_vertices.empty() || !m_device) {
      return;
    }

    m_transformedVerts.resize(m_vertices.size());
    for (size_t i = 0; i < m_vertices.size(); ++i) {
      m_transformedVerts[i].pos[0] = 2.0f * (m_vertices[i].position.x - cameraView.position.x) /
                                         cameraView.size.x -
                                     1.0f;
      m_transformedVerts[i].pos[1] = -2.0f * (m_vertices[i].position.y - cameraView.position.y) /
                                         cameraView.size.y +
                                     1.0f;
      m_transformedVerts[i].color[0] = m_vertices[i].color.r / 255.f;
      m_transformedVerts[i].color[1] = m_vertices[i].color.g / 255.f;
      m_transformedVerts[i].color[2] = m_vertices[i].color.b / 255.f;
      m_transformedVerts[i].color[3] = m_vertices[i].color.a / 255.f;
    }

    const Uint32 dataSize = static_cast<Uint32>(m_transformedVerts.size() * sizeof(GPULineVertex));

    if (!m_vertexBuffer || dataSize > m_vertexBufferSize) {
      if (m_vertexBuffer) {
        GPU_RELEASE_BUFFER(m_device, m_vertexBuffer);
      }
      SDL_GPUBufferCreateInfo vbInfo{};
      vbInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
      vbInfo.size = dataSize;
      m_vertexBuffer = SDL_CreateGPUBuffer(m_device, &vbInfo);
      if (!m_vertexBuffer) {
        return;
      }
      m_vertexBufferSize = dataSize;
    }

    SDL_GPUTransferBufferCreateInfo tbInfo{};
    tbInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbInfo.size = dataSize;
    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(m_device, &tbInfo);
    if (!tb) {
      return;
    }

    void *mapped = SDL_MapGPUTransferBuffer(m_device, tb, false);
    if (!mapped) {
      SDL_ReleaseGPUTransferBuffer(m_device, tb);
      return;
    }
    memcpy(mapped, m_transformedVerts.data(), dataSize);
    SDL_UnmapGPUTransferBuffer(m_device, tb);

    SDL_GPUCopyPass              *copy = SDL_BeginGPUCopyPass(commandBuffer);
    SDL_GPUTransferBufferLocation src{tb, 0};
    SDL_GPUBufferRegion           dst{m_vertexBuffer, 0, dataSize};
    SDL_UploadToGPUBuffer(copy, &src, &dst, false);
    SDL_EndGPUCopyPass(copy);

    SDL_ReleaseGPUTransferBuffer(m_device, tb);
  }

  void PrimitiveArray::draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *,
                            const FloatRect &) const {
    if (m_vertices.empty() || !m_device || !m_vertexBuffer) {
      return;
    }

    SDL_GPUBufferBinding binding{m_vertexBuffer, 0};
    SDL_BindGPUVertexBuffers(renderPass, 0, &binding, 1);
    SDL_DrawGPUPrimitives(renderPass, static_cast<Uint32>(m_vertices.size()), 1, 0, 0);
  }

  void PrimitiveArray::prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const {
    renderer.getPrimitivePipeline().bind(renderPass, getSDLPrimitiveType());
  }

  void PrimitiveArray::emit(RenderQueue &, const FloatRect &) const {
  }

  void PrimitiveArray::emit(RenderQueue &queue) const {
    if (!m_vertices.empty()) {
      queue.lines(m_vertices, m_type);
    }
  }

}