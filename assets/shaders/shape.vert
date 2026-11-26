#version 330 core
layout (location = 0) in vec2 aCorner;
layout (location = 1) in vec2 iCenter;
layout (location = 2) in vec2 iHalfSize;
layout (location = 3) in vec4 iColor;
layout (location = 4) in float iCorner;

uniform mat4 uViewProj;
uniform float uPixelsPerMeter;

out vec2 vLocal;
out vec2 vHalfSize;
out vec4 vColor;
out float vCorner;

void main()
{
	vec2 size = iHalfSize + vec2(1.5 / uPixelsPerMeter);
	vLocal = aCorner * size;
	vHalfSize = iHalfSize;
	vColor = iColor;
	vCorner = iCorner;
	gl_Position = uViewProj * vec4(iCenter + vLocal, 0.0, 1.0);
}