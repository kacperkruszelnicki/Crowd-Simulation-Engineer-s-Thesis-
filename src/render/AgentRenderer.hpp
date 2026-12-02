#pragma once
#include "render/Shader.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

// Rysowanie pasażerów jako kół z funkcji odległości (SDF).
// Tryb instancyjny: jedno glDrawArraysInstanced dla wszystkich pasażerów.
// Tryb klasyczny (do porównania): osobne glDrawArrays dla każdego pasażera.

struct AgentInstance 
{
    glm::vec2 position;   
    glm::vec2 direction;  
    glm::vec4 color;      
    float radius;        
};

enum class RenderMode { Instanced, Naive };

class AgentRenderer 
{
public:
    AgentRenderer();
    ~AgentRenderer();
    AgentRenderer(const AgentRenderer&) = delete;
    AgentRenderer& operator=(const AgentRenderer&) = delete;

    void draw(const std::vector<AgentInstance>& agents, const glm::mat4& viewProj,
        float pixelsPerMeter, RenderMode mode);

    int lastDrawCalls() const { return drawCalls_; }

private:
    void drawInstanced(const std::vector<AgentInstance>& agents);
    void drawNaive(const std::vector<AgentInstance>& agents);

    Shader shader_;
    GLuint vao_ = 0;
    GLuint quadVbo_ = 0;       
    GLuint instanceVbo_ = 0;  
    int drawCalls_ = 0;
};