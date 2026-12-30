#pragma once
#include <GL/glew.h>
#include <string>
#include <cctype>
#include <cmath>
#include <algorithm>

static const char* HUD_VERT_SHADER = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec2 uCenter;
uniform vec2 uSize;
void main() {
    vec2 pos = uCenter + aPos * uSize;
    gl_Position = vec4(pos, 0.0, 1.0);
}
)";

static const char* HUD_FRAG_SHADER = R"(
#version 330 core
out vec4 FragColor;
uniform vec4 uColor;
void main() {
    FragColor = uColor;
}
)";

class HUDRenderer {
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint program = 0;
    GLint locCenter = -1;
    GLint locSize = -1;
    GLint locColor = -1;

    bool init() {
        GLuint vs = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vs, 1, &HUD_VERT_SHADER, nullptr);
        glCompileShader(vs);

        GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fs, 1, &HUD_FRAG_SHADER, nullptr);
        glCompileShader(fs);

        program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        glDeleteShader(vs);
        glDeleteShader(fs);

        locCenter = glGetUniformLocation(program, "uCenter");
        locSize = glGetUniformLocation(program, "uSize");
        locColor = glGetUniformLocation(program, "uColor");

        float quadVerts[] = {
            -0.5f, -0.5f,
             0.5f, -0.5f,
             0.5f,  0.5f,
            -0.5f, -0.5f,
             0.5f,  0.5f,
            -0.5f,  0.5f
        };
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
        return true;
    }

    void begin() {
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(program);
        glBindVertexArray(vao);
    }

    void drawRect(float cx, float cy, float w, float h, float r, float g, float b, float a) {
        glUniform2f(locCenter, cx, cy);
        glUniform2f(locSize, w, h);
        glUniform4f(locColor, r, g, b, a);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    void drawSpeedLines(float intensity, float time, float r, float g, float b) {
        intensity = std::clamp(intensity, 0.0f, 1.0f);
        if (intensity <= 0.01f) return;

        const int count = 6;
        for (int i = 0; i < count; ++i) {
            float phase = time * 14.0f + static_cast<float>(i) * 1.37f;
            float flicker = 0.45f + 0.55f * std::abs(std::sin(phase));
            float y = -0.78f + (static_cast<float>(i) / (count - 1)) * 1.56f;
            y += std::sin(phase * 0.7f) * 0.04f;

            float w = (0.10f + 0.14f * flicker) * intensity;
            float h = 0.006f + 0.006f * flicker;
            float alpha = intensity * flicker * 0.42f;

            float offset = 0.99f - w * 0.5f;
            drawRect(-offset, y, w, h, r, g, b, alpha);
            drawRect(offset, y, w, h, r, g, b, alpha);
        }
    }

    void drawText(const std::string& text, float cx, float cy, float pixelSize, float aspect,
        float r, float g, float b, float a) {
        if (text.empty()) return;
        float pxW = pixelSize / aspect;
        float pxH = pixelSize;
        float charAdvance = 6.0f * pxW;
        float totalW = (text.size() * 6.0f - 1.0f) * pxW;
        float startX = cx - totalW * 0.5f;
        float startY = cy + 3.0f * pxH;

        for (size_t i = 0; i < text.size(); ++i) {
            const char* rows = getGlyph(static_cast<char>(std::toupper(static_cast<unsigned char>(text[i]))));
            if (!rows) continue;
            float ox = startX + i * charAdvance;
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (rows[row * 5 + col] == '#') {
                        float x = ox + (col + 0.5f) * pxW;
                        float y = startY - (row + 0.5f) * pxH;
                        drawRect(x, y, pxW * 1.02f, pxH * 1.02f, r, g, b, a);
                    }
                }
            }
        }
    }

    void end() {
        glBindVertexArray(0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    void destroy() {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        if (program) glDeleteProgram(program);
    }

private:
    static const char* getGlyph(char c) {
        switch (c) {
        case 'A': return ".###.#...##...######...##...##...#.";
        case 'B': return "####.#...##...#####.#...##...#####.";
        case 'C': return ".#####...##....#....#....#...#.###.";
        case 'D': return "####.#...##...##...##...##...#####.";
        case 'E': return "######....#....####.#....#....#####";
        case 'F': return "######....#....####.#....#....#....";
        case 'G': return ".#####...##....#.####...##...#.###.";
        case 'H': return "#...##...##...######...##...##...#.";
        case 'I': return ".###...#....#....#....#....#...###.";
        case 'J': return "..###...#....#....#.#..#.#..#..##..";
        case 'K': return "#...##..#.#.#..##...#.#..#..#.#...#";
        case 'L': return "#....#....#....#....#....#....#####";
        case 'M': return "#...###.###.#.##.#.##...##...##...#";
        case 'N': return "#...###..##.#.##..###...##...##...#";
        case 'O': return ".###.#...##...##...##...##...#.###.";
        case 'P': return "####.#...##...#####.#....#....#....";
        case 'Q': return ".###.#...##...##...##.#.##..#..##.#";
        case 'R': return "####.#...##...#####.#.#..#..#.#...#";
        case 'S': return ".#####....#.....###.....##...#.###.";
        case 'T': return "#####..#....#....#....#....#....#..";
        case 'U': return "#...##...##...##...##...##...#.###.";
        case 'V': return "#...##...##...##...##...#.#.#...#..";
        case 'W': return "#...##...##...##.#.##.###.##.##...#";
        case 'X': return "#...##...#.#.#...#...#.#.#...##...#";
        case 'Y': return "#...##...#.#.#...#....#....#....#..";
        case 'Z': return "#####....#...#...#...#...#....#####";
        case '0': return ".###.#...##..###.#.###..##...#.###.";
        case '1': return "..#...##....#....#....#....#...###.";
        case '2': return ".###.#...#....#..##.#....#....#####";
        case '3': return "####.....#...#.###.....##...#.###..";
        case '4': return "#...##...##...######....#....#....#";
        case '5': return "######....####.....#....##...#.###.";
        case '/': return "....#...#...#...#...#...#...#......";
        case '[': return ".###.#....#....#....#....#.....###.";
        case ']': return ".###.....#....#....#....#....#.###.";
        case '.': return "...........................##..##..";
        case ':': return "..........##...##........##...##...";
        case ' ': return nullptr;
        default:  return nullptr;
        }
    }
};