#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aHeight;
layout (location = 2) in vec2 aUV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out float vHeight;
out vec2 vUV;
out vec3 vFragPos;

void main() {
    vHeight  = aHeight;
    vUV      = aUV * 32.0;
    vFragPos = vec3(model * vec4(aPos, 1.0));
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}