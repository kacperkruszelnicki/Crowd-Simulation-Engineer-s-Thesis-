#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Kamera 2D: środek widoku i skala w pikselach na metr (2-300).
// Tworzy macierz rzutu prostokątnego; przybliżanie względem kursora.

class Camera2D 
{
public:
    glm::vec2 center{ 0.0f, 0.0f };   
    float pixelsPerMeter = 15.0f;  
    glm::vec2 viewport{ 1280.0f, 720.0f };  

    glm::mat4 viewProj() const 
    {
        const glm::vec2 half = viewport * 0.5f / pixelsPerMeter;
        return glm::ortho(center.x - half.x, center.x + half.x,
            center.y - half.y, center.y + half.y,
            -1.0f, 1.0f);
    }

    glm::vec2 screenToWorld(glm::vec2 px) const 
    {
        return { center.x + (px.x - viewport.x * 0.5f) / pixelsPerMeter,
                center.y - (px.y - viewport.y * 0.5f) / pixelsPerMeter };
    }

    glm::vec2 worldToScreen(glm::vec2 world) const
    {
        return { (world.x - center.x) * pixelsPerMeter + viewport.x * 0.5f,
                viewport.y * 0.5f - (world.y - center.y) * pixelsPerMeter };
    }

    void panPixels(glm::vec2 deltaPx) 
    {
        center.x -= deltaPx.x / pixelsPerMeter;
        center.y += deltaPx.y / pixelsPerMeter;
    }

    void zoomAt(glm::vec2 px, float factor) 
    {
        const glm::vec2 before = screenToWorld(px);
        pixelsPerMeter = glm::clamp(pixelsPerMeter * factor, 2.0f, 300.0f);
        const glm::vec2 after = screenToWorld(px);
        center += before - after;
    }

    void fit(glm::vec2 min, glm::vec2 max, float margin = 0.92f) 
    {
        center = (min + max) * 0.5f;
        const glm::vec2 size = max - min;
        pixelsPerMeter = glm::min(viewport.x / size.x, viewport.y / size.y) * margin;
    }

    glm::vec2 visibleMin() const { return center - viewport * 0.5f / pixelsPerMeter; }
    glm::vec2 visibleMax() const { return center + viewport * 0.5f / pixelsPerMeter; }
};