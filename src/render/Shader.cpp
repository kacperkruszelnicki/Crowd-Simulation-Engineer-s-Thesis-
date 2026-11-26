#include "render/Shader.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

    std::string readFile(const std::string& path) 
    {
        std::ifstream file(path);
        if (!file)
            throw std::runtime_error("Nie mozna otworzyc pliku: " + path);
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    GLuint compile(GLenum type, const std::string& source, const std::string& path) 
    {
        GLuint shader = glCreateShader(type);
        const char* src = source.c_str();
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);

        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            glDeleteShader(shader);
            throw std::runtime_error("Blad kompilacji " + path + ":\n" + log);
        }
        return shader;
    }

} 

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) 
{
    const GLuint vs = compile(GL_VERTEX_SHADER, readFile(vertexPath), vertexPath);
    GLuint fs = 0;
    try 
    {
        fs = compile(GL_FRAGMENT_SHADER, readFile(fragmentPath), fragmentPath);
    }
    catch (...) 
    {
        glDeleteShader(vs);
        throw;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    glDeleteShader(vs);  
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
        glDeleteProgram(program_);
        program_ = 0;
        throw std::runtime_error("Blad linkowania " + vertexPath + " + " + fragmentPath + ":\n" + log);
    }
}

Shader::~Shader() {
    if (program_)
        glDeleteProgram(program_);
}

void Shader::use() const {
    glUseProgram(program_);
}

GLint Shader::location(const char* name) const 
{

    return glGetUniformLocation(program_, name);
}

void Shader::setInt(const char* name, int value) const 
{
    glUniform1i(location(name), value);
}

void Shader::setFloat(const char* name, float value) const 
{
    glUniform1f(location(name), value);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const 
{
    glUniform2fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const char* name, const glm::vec4& value) const 
{
    glUniform4fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setMat4(const char* name, const glm::mat4& value) const 
{
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}