#include "render/AgentRenderer.hpp"
#include <cstddef> 

AgentRenderer::AgentRenderer()
    : shader_(ASSETS_DIR "shaders/agent.vert", ASSETS_DIR "shaders/agent.frag")
{
    const float corners[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f,
    };

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &quadVbo_);
    glGenBuffers(1, &instanceVbo_);
    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, quadVbo_); // wspólny prostokąt, wysyłany do karty raz
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_); // bufor instancji: dane pasażerów
    const GLsizei stride = sizeof(AgentInstance);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(AgentInstance, position));
    glVertexAttribDivisor(1, 1); // zmiana raz na instancję, nie na wierzchołek

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(AgentInstance, direction));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(AgentInstance, color));
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(AgentInstance, radius));
    glVertexAttribDivisor(4, 1);

    glBindVertexArray(0);
}

AgentRenderer::~AgentRenderer() 
{
    glDeleteBuffers(1, &instanceVbo_);
    glDeleteBuffers(1, &quadVbo_);
    glDeleteVertexArrays(1, &vao_);
}

void AgentRenderer::draw(const std::vector<AgentInstance>& agents, const glm::mat4& viewProj,
    float pixelsPerMeter, RenderMode mode) 
{
    drawCalls_ = 0;
    if (agents.empty())
        return;

    shader_.use();
    shader_.setMat4("uViewProj", viewProj);
    shader_.setFloat("uPixelsPerMeter", pixelsPerMeter);

    glBindVertexArray(vao_);
    if (mode == RenderMode::Instanced)
        drawInstanced(agents);
    else
        drawNaive(agents);
    glBindVertexArray(0);
}

void AgentRenderer::drawInstanced(const std::vector<AgentInstance>& agents) 
{
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    glBufferData(GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(agents.size() * sizeof(AgentInstance)),
        agents.data(), GL_STREAM_DRAW); // nowe dane w każdej klatce

    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(agents.size())); // wszyscy pasażerowie jednym wywołaniem
    drawCalls_ = 1;
}

void AgentRenderer::drawNaive(const std::vector<AgentInstance>& agents) 
{
    for (GLuint i = 1; i <= 4; ++i)
        glDisableVertexAttribArray(i);

    for (const AgentInstance& a : agents) 
    {
        glVertexAttrib2f(1, a.position.x, a.position.y); // tryb klasyczny: dane ustawiane osobno
        glVertexAttrib2f(2, a.direction.x, a.direction.y);
        glVertexAttrib4f(3, a.color.r, a.color.g, a.color.b, a.color.a);
        glVertexAttrib1f(4, a.radius);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);   // osobne wywołanie dla każdego pasażera
    }
    drawCalls_ = static_cast<int>(agents.size());

    for (GLuint i = 1; i <= 4; ++i)
        glEnableVertexAttribArray(i);
}