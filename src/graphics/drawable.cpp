#include "flint/graphics/drawable.h"

#include "flint/graphics/render-queue.h"

namespace Flint {
  void Drawable::emit(RenderQueue &queue, const FloatRect &cameraView) const {
    queue.custom([this](GPURenderer &renderer, SDL_GPURenderPass *pass, SDL_GPUCommandBuffer *cmd,
                        const FloatRect &view) {
      this->prepareDraw(renderer, pass);
      this->draw(pass, cmd, view);
    });
  }
}