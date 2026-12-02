#version 330 core

// Zaokraglony prostokat z funkcji odleglosci (sdRoundBox), wygladzanie jak w agent.frag.

in vec2 vLocal;
in vec2 vHalfSize;
in vec4 vColor;
in float vCorner;
uniform float uPixelsPerMeter;
out vec4 FragColor;

float sdRoundBox(vec2 p, vec2 halfSize, float r)
{
	vec2 q = abs(p) - halfSize + vec2(r);
	return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main()
{
	float pixel = 1.0 / uPixelsPerMeter;
	float r = min(vCorner, min(vHalfSize.x, vHalfSize.y));
	float d = sdRoundBox(vLocal, vHalfSize, r);
	float alpha = clamp(0.5 - d / pixel, 0.0, 1.0);
	if (alpha <= 0.0)
	{
		discard;
	}
	FragColor = vec4(vColor.rgb, vColor.a * alpha);
}