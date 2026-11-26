#include "render/LineRenderer.hpp"

#include <cstddef>

LineRenderer::LineRenderer()
    : shader_(ASSETS_DIR "shaders/line.vert", ASSETS_DIR "shaders/line.frag")
{
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);
}

LineRenderer::~LineRenderer() 
{
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void LineRenderer::add(glm::vec2 a, glm::vec2 b, const glm::vec4& color) 
{
    vertices_.push_back({ a, color });
    vertices_.push_back({ b, color });
}

void LineRenderer::addRect(glm::vec2 min, glm::vec2 max, const glm::vec4& color) 
{
    add({ min.x, min.y }, { max.x, min.y }, color);
    add({ max.x, min.y }, { max.x, max.y }, color);
    add({ max.x, max.y }, { min.x, max.y }, color);
    add({ min.x, max.y }, { min.x, min.y }, color);
}

void LineRenderer::addCross(glm::vec2 c, float size, const glm::vec4& color) 
{
    add(c + glm::vec2(-size, -size), c + glm::vec2(size, size), color);
    add(c + glm::vec2(-size, size), c + glm::vec2(size, -size), color);
}

void LineRenderer::draw(const glm::mat4& viewProj) 
{
    if (vertices_.empty())
        return;

    shader_.use();
    shader_.setMat4("uViewProj", viewProj);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
        vertices_.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices_.size()));
    glBindVertexArray(0);
}