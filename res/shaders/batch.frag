// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText:  2025-2026 Manuel Osorio
#version 450

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in vec2 fragParams;

layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform sampler2D texSampler;

void main() {
    vec4 texColor = texture(texSampler, fragTexCoord);
    vec4 color = texColor * fragColor;

    if (fragParams.x > 0.0) {

        float dist = length(fragTexCoord - vec2(0.5)) * 2.0 * fragParams.x;
        float edge = fwidth(dist);
        float outer = 1.0 - smoothstep(fragParams.x - edge, fragParams.x, dist);
        float inner = smoothstep(fragParams.y - edge, fragParams.y, dist);
        color.a *= outer * inner;
    }

    outColor = color;
}