#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

// Wczytanie shadera wierzchołków i fragmentów z plików, kompilacja i łączenie w program.
// Błąd zgłaszany jest wyjątkiem z nazwą pliku i komunikatem sterownika.

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setVec4(const char* name, const glm::vec4& value) const;
    void setMat4(const char* name, const glm::mat4& value) const;

private:
    GLint location(const char* name) const;
    GLuint program_ = 0;
};