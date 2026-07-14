#pragma once
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {
  struct BatchVertex {
      Vec2f position;
      Vec2f uv;
      Color color;
      Vec2f shapeParams;
  };

  static_assert(sizeof(BatchVertex) == 28,
                "BatchVertex layout drifted — BatchPipeline declares a 28-byte stride");

  struct GPULineVertex {
      float pos[2];
      float color[4];
  };
}