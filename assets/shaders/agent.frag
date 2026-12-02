#version 330 core

// Kolo z funkcji odleglosci: pokrycie piksela clamp(0.5 - d/p, 0, 1) daje gladka krawedz,
// do tego ciemniejsza obwodka i kreska kierunku ruchu (SDF odcinka).

in vec2 vLocal;
in vec2 vDir;
in vec4 vColor;
in float vRadius;

uniform float uPixelsPerMeter;

out vec4 FragColor;

float sdSegment(vec2 p, vec2 a, vec2 b) 
{
    vec2 pa = p - a;
    vec2 ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

float coverage(float dist, float pixel) 
{
    return clamp(0.5 - dist / pixel, 0.0, 1.0);
}

void main() 
{
    float pixel = 1.0 / uPixelsPerMeter;         
    float dCircle = length(vLocal) - vRadius;     

    float alpha = coverage(dCircle, pixel);
    if (alpha <= 0.0)
        discard;                                  

    vec3 dark = vColor.rgb * 0.55;

    float outline = max(vRadius * 0.14, pixel);
    float inner = coverage(dCircle + outline, pixel);
    vec3 color = mix(dark, vColor.rgb, inner);

    if (dot(vDir, vDir) > 0.0001) 
    {
        float width = max(vRadius * 0.12, pixel);
        float dLine = sdSegment(vLocal, vec2(0.0), vDir * vRadius * 0.9) - width;
        color = mix(color, dark, coverage(dLine, pixel));
    }

    FragColor = vec4(color, vColor.a * alpha);
}