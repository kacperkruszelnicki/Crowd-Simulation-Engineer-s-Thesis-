#version 330 core

// Powieksza wspolny prostokat do promienia pasazera (+1,5 piksela marginesu)
// i ustawia go w polozeniu pasazera (dane instancji).

layout (location = 0) in vec2 aCorner;   
layout (location = 1) in vec2 iPos;      
layout (location = 2) in vec2 iDir;     
layout (location = 3) in vec4 iColor;    
layout (location = 4) in float iRadius;  

uniform mat4 uViewProj;        
uniform float uPixelsPerMeter; 

out vec2 vLocal;   
out vec2 vDir;
out vec4 vColor;
out float vRadius;

void main()
{
    float size = iRadius + 1.5 / uPixelsPerMeter;
    vLocal  = aCorner * size;
    vDir    = iDir;
    vColor  = iColor;
    vRadius = iRadius;
    gl_Position = uViewProj * vec4(iPos + vLocal, 0.0, 1.0);
}