// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText:  2025-2026 Manuel Osorio
#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec4 inColor;
layout(location = 3) in vec2 inParams;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec4 fragColor;
layout(location = 2) out vec2 fragParams;

layout(set = 1, binding = 0) uniform UBO {
    mat4 projection;
} ubo;

void main() {
    gl_Position = ubo.projection * vec4(inPosition, 0.0, 1.0);
    gl_Position.y = -gl_Position.y;
    fragTexCoord = inTexCoord;
    fragColor = inColor;
    fragParams = inParams;
}