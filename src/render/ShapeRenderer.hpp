#pragma once
#include "render/Shader.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

// Rysowanie elementów kabiny jako zaokrąglonych prostokątów (SDF), zawsze instancyjnie.

struct ShapeInstance
{
	glm::vec2 center;
	glm::vec2 halfSize;
	glm::vec4 color;
	float corner;
};

class ShapeRenderer
{
public:
	ShapeRenderer();
	~ShapeRenderer();
	ShapeRenderer(const ShapeRenderer&) = delete;
	ShapeRenderer& operator = (const ShapeRenderer&) = delete;

	void clear() { shapes_.clear(); }
	void add(glm::vec2 center, glm::vec2 halfSize, const glm::vec4& color, float corner = 0.0f)
	{
		shapes_.push_back({ center, halfSize, color, corner });
	}
	void draw(const glm::mat4& viewProj, float pixelsPerMeter);
	std::size_t count() const { return shapes_.size(); }

private:
	Shader shader_;
	GLuint vao_ = 0;
	GLuint quadVbo_ = 0;
	GLuint instanceVbo_ = 0;
	std::vector<ShapeInstance> shapes_;
};