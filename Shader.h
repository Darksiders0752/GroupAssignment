#pragma once
#include <GL/glew.h>
#include <iostream>
#include <string>
#include "Math3D.h"
using namespace std;

class Shader {
public:
    unsigned int ID = 0;

    bool init(const char* vertexSrc, const char* fragmentSrc) {
        unsigned int vert = compile(GL_VERTEX_SHADER, vertexSrc, "VERTEX");
        unsigned int frag = compile(GL_FRAGMENT_SHADER, fragmentSrc, "FRAGMENT");

        ID = glCreateProgram();
        glAttachShader(ID, vert);
        glAttachShader(ID, frag);
        glLinkProgram(ID);

        int success = 0;
        glGetProgramiv(ID, GL_LINK_STATUS, &success);
        if (!success) {
            char log[512];
            glGetProgramInfoLog(ID, 512, nullptr, log);
            cerr << "SHADER LINK ERROR:\n" << log << "\n";
        }

        glDeleteShader(vert);
        glDeleteShader(frag);
        return success != 0;
    }

    void use() const {
        glUseProgram(ID);
    }

    void setMat4(const char* name, const Mat4& mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name), 1, GL_FALSE, mat.m);
    }

    void setVec3(const char* name, const Vec3& v) const {
        glUniform3f(glGetUniformLocation(ID, name), v.x, v.y, v.z);
    }

    void setFloat(const char* name, float v) const {
        glUniform1f(glGetUniformLocation(ID, name), v);
    }

    void destroy() {
        if (ID != 0) {
            glDeleteProgram(ID);
            ID = 0;
        }
    }

private:
    static unsigned int compile(GLenum type, const char* src, const char* label) {
        unsigned int shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);

        int success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char log[512];
            glGetShaderInfoLog(shader, 512, nullptr, log);
            cerr << "SHADER COMPILE ERROR (" << label << "):\n" << log << "\n";
        }
        return shader;
    }
};

// Inline GLSL Shaders: Directional lighting + distance fog
inline const char* BASIC_VERT_SHADER = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

out vec3 vNormal;
out vec3 vFragPos;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = aNormal; // Valid since we only use uniform/non-rotated translate+scale
    gl_Position = uProjection * uView * worldPos;
}
)";

inline const char* BASIC_FRAG_SHADER = R"(
#version 330 core
in vec3 vNormal;
in vec3 vFragPos;

out vec4 FragColor;

uniform vec3 uColor;
uniform vec3 uViewPos;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

void main() {
    // Simple ambient + directional light so box faces read clearly in 3D
    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(vec3(0.4, 1.0, 0.3));
    float diff = max(dot(norm, lightDir), 0.0);
    float ambient = 0.45;
    vec3 litColor = uColor * (ambient + diff * 0.55);

    // Distance fog for liminal atmosphere
    float dist = length(vFragPos - uViewPos);
    float fogFactor = clamp((uFogEnd - dist) / (uFogEnd - uFogStart), 0.0, 1.0);
    vec3 finalColor = mix(uFogColor, litColor, fogFactor);

    FragColor = vec4(finalColor, 1.0);
}
)";