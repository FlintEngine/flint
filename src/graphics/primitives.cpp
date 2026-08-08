// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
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

  void PrimitiveArray::emit(RenderQueue &queue) const {
    if (!m_vertices.empty()) {
      queue.lines(m_vertices, m_type);
    }
  }

}