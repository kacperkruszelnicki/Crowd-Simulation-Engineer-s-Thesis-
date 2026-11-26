#include "render/ShapeRenderer.hpp"
#include <cstddef>

ShapeRenderer::ShapeRenderer() : shader_(ASSETS_DIR "shaders/shape.vert", ASSETS_DIR "shaders/shape.frag")
{
	const float corners[] = { -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f };

    glGenVertexArrays(1, &vao_);      
    glGenBuffers(1, &quadVbo_);
    glGenBuffers(1, &instanceVbo_);
    glBindVertexArray(vao_);

	glBindBuffer(GL_ARRAY_BUFFER, quadVbo_);
	glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    const GLsizei stride = sizeof(ShapeInstance);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(ShapeInstance, center));
    glVertexAttribDivisor(1, 1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(ShapeInstance, halfSize));
    glVertexAttribDivisor(2, 1);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(ShapeInstance, color));
    glVertexAttribDivisor(3, 1);
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(ShapeInstance, corner));
    glVertexAttribDivisor(4, 1);

    glBindVertexArray(0);
}

ShapeRenderer::~ShapeRenderer() 
{
    glDeleteBuffers(1, &instanceVbo_);
    glDeleteBuffers(1, &quadVbo_);
    glDeleteVertexArrays(1, &vao_);
}

void ShapeRenderer::draw(const glm::mat4& viewProj, float pixelsPerMeter) 
{
    if (shapes_.empty())
        return;
    shader_.use();
    shader_.setMat4("uViewProj", viewProj);
    shader_.setFloat("uPixelsPerMeter", pixelsPerMeter);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(shapes_.size() * sizeof(ShapeInstance)), shapes_.data(), GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(shapes_.size()));
    glBindVertexArray(0);
}