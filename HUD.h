#pragma once
#include <GL/glew.h>
#include "Math3D.h"
#include "Shader.h"

inline const char* HUD_VERT_SHADER = R"(
#version 330 core
layout (location = 0) in vec2 aPos;

uniform vec2 uCenter;
uniform vec2 uSize;

void main() {
    vec2 pos = uCenter + aPos * uSize;
    gl_Position = vec4(pos, 0.0, 1.0);
}
)";

inline const char* HUD_FRAG_SHADER = R"(
#version 330 core
out vec4 FragColor;
uniform vec4 uColor;

void main() {
    FragColor = uColor;
}
)";

class HUDRenderer {
public:
    Shader shader;
    unsigned int VAO = 0;
    unsigned int VBO = 0;

    bool init() {
        if (!shader.init(HUD_VERT_SHADER, HUD_FRAG_SHADER)) {
            return false;
        }

        // Unit quad centered at (0,0) with width/height = 1 (-0.5 to +0.5)
        const float quadVerts[] = {
            -0.5f, -0.5f,
             0.5f, -0.5f,
             0.5f,  0.5f,
             0.5f,  0.5f,
            -0.5f,  0.5f,
            -0.5f, -0.5f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        return true;
    }

    // Draws a 2D rectangle in NDC space (-1..1 for both X and Y)
    void drawRect(float cx, float cy, float w, float h, float r, float g, float b, float a = 1.0f) const {
        glUniform2f(glGetUniformLocation(shader.ID, "uCenter"), cx, cy);
        glUniform2f(glGetUniformLocation(shader.ID, "uSize"), w, h);
        glUniform4f(glGetUniformLocation(shader.ID, "uColor"), r, g, b, a);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    void begin() const {
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader.use();
    }

    void end() const {
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    void destroy() {
        if (VAO != 0) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
        if (VBO != 0) { glDeleteBuffers(1, &VBO); VBO = 0; }
        shader.destroy();
    }
};