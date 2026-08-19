#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    float aspect; // height/width, scales X to keep shape
} pc;

layout(location = 0) out vec3 fragColor;

void main() {
    gl_Position = vec4(inPosition * vec2(pc.aspect, 1.0), 0.0, 1.0);
    fragColor = inColor;
}