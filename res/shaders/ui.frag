// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText:  2025-2026 Manuel Osorio
#version 450

layout(location = 0) in vec2 vTexCoord;
layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform sampler2D uFontTexture;
layout(set = 3, binding = 0) uniform ColorBlock {
    vec4 uColor;
} colorData;

void main() {
    vec4 sampled = texture(uFontTexture, vTexCoord);
    if (sampled.a < 0.01)
        discard;
    outColor = sampled * colorData.uColor;
}
