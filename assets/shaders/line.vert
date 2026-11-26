#version 330 core

layout (location = 0) in vec2 aPos;   
layout (location = 1) in vec4 aColor;

uniform mat4 uViewProj;

out vec4 vColor;

void main() 
{
    vColor = aColor;
    gl_Position = uViewProj * vec4(aPos, 0.0, 1.0);
}