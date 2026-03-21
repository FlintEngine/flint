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
    vec4 pos = ubo.projection * ubo.model * vec4(inPosition, 1.0);
    gl_Position = vec4(pos.x, -pos.y, pos.z, pos.w);
    fragTexCoord = ubo.uvOffset + inTexCoord * ubo.uvScale;
    fragColor = ubo.color;
}