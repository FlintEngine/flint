#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec4 fragColor;

layout(set = 1, binding = 0) uniform UniformData {
    mat4 model;
    mat4 projection;
    vec4 color;
    vec2 uvOffset;
    vec2 uvScale;
} ubo;

void main() {
    gl_Position = ubo.projection * ubo.model * vec4(inPosition, 1.0);
    fragTexCoord = ubo.uvOffset + inTexCoord * ubo.uvScale;
    fragColor = ubo.color;
}