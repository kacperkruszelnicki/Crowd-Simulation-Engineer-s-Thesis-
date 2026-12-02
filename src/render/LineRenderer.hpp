#pragma once
#include "render/Shader.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

// Rysowanie odcinków (GL_LINES): obrys kadłuba i skrzydeł oraz trasy pasażerów.

class LineRenderer 
{
public:
    LineRenderer();
    ~LineRenderer();

    LineRenderer(const LineRenderer&) = delete;
    LineRenderer& operator=(const LineRenderer&) = delete;

    void clear() { vertices_.clear(); }
    void add(glm::vec2 a, glm::vec2 b, const glm::vec4& color);
    void addRect(glm::vec2 min, glm::vec2 max, const glm::vec4& color);
    void addCross(glm::vec2 center, float size, const glm::vec4& color);
    void draw(const glm::mat4& viewProj);

private:
    struct Vertex 
    {
        glm::vec2 position;
        glm::vec4 color;
    };

    Shader shader_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    std::vector<Vertex> vertices_;
};