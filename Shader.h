#pragma once
#include <glad/glad.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

class Shader {
public:
    unsigned int ID;

    Shader(const char* vertPath, const char* fragPath) {
        std::string vertCode = readFile(vertPath);
        std::string fragCode = readFile(fragPath);

        const char* vCode = vertCode.c_str();
        const char* fCode = fragCode.c_str();

        unsigned int vert = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vert, 1, &vCode, nullptr);
        glCompileShader(vert);
        checkErrors(vert, "VERTEX");

        unsigned int frag = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(frag, 1, &fCode, nullptr);
        glCompileShader(frag);
        checkErrors(frag, "FRAGMENT");

        ID = glCreateProgram();
        glAttachShader(ID, vert);
        glAttachShader(ID, frag);
        glLinkProgram(ID);
        checkErrors(ID, "PROGRAM");

        glDeleteShader(vert);
        glDeleteShader(frag);
    }

    void use() { glUseProgram(ID); }

    void setMat4(const std::string& name, const glm::mat4& mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
    }

    void setVec3(const std::string& name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(v));
    }

    void setFloat(const std::string& name, float v) const {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), v);
    }

    void setInt(const std::string& name, int v) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), v);
    }

private:
    std::string readFile(const char* path) {
        std::ifstream file;
        std::stringstream stream;
        file.open(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open shader: " << path << std::endl;
            return "";
        }
        stream << file.rdbuf();
        return stream.str();
    }

    void checkErrors(unsigned int shader, const std::string& type) {
        int success;
        char log[1024];
        if (type != "PROGRAM") {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(shader, 1024, nullptr, log);
                std::cerr << "SHADER ERROR [" << type << "]:\n" << log << std::endl;
            }
        } else {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(shader, 1024, nullptr, log);
                std::cerr << "PROGRAM LINK ERROR:\n" << log << std::endl;
            }
        }
    }
};