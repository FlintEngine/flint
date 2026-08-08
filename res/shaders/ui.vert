// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText:  2025-2026 Manuel Osorio
#version 450

layout(set = 1, binding = 0) uniform PushConstants {
    vec2 screenSize;
    vec2 offset;
} pc;

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aTexCoord;
layout(location = 0) out vec2 vTexCoord;

void main() {
    vec2 pixel = aPosition + pc.offset;

    float ndc_x = (pixel.x / pc.screenSize.x) * 2.0 - 1.0;
    float ndc_y = 1.0 - (pixel.y / pc.screenSize.y) * 2.0;

    gl_Position = vec4(ndc_x, ndc_y, 0.0, 1.0);
    vTexCoord = aTexCoord;
}
