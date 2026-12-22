#pragma comment(lib, "opengl32.lib")

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

#include "Math3D.h"
#include "Shader.h"
#include "BoxRenderer.h"
#include "World.h"
#include "Player.h"
#include "Section1.h"
#include "Section2.h"
#include "Enemies.h"
#include "HUD.h"

int gWidth = 1280;
int gHeight = 720;

Player gPlayer;
bool gFirstMouse = true;
double gLastMouseX = 640.0;
double gLastMouseY = 360.0;

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    gWidth = width > 0 ? width : 1;
    gHeight = height > 0 ? height : 1;
    glViewport(0, 0, gWidth, gHeight);
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (gFirstMouse) {
        gLastMouseX = xpos;
        gLastMouseY = ypos;
        gFirstMouse = false;
    }
    float xoffset = static_cast<float>(xpos - gLastMouseX);
    float yoffset = static_cast<float>(gLastMouseY - ypos);
    gLastMouseX = xpos;
    gLastMouseY = ypos;

    gPlayer.processMouse(xoffset, yoffset);
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(gWidth, gHeight, "ISOLATION//UNKNOWN", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    Shader shader;
    if (!shader.init(BASIC_VERT_SHADER, BASIC_FRAG_SHADER)) {
        return -1;
    }

    BoxRenderer box;
    box.init();

    HUDRenderer hud;
    if (!hud.init()) {
        return -1;
    }

    const Vec3 spawnPos(0.0f, 0.0f, 4.0f);
    std::vector<LevelBox> section1Level = buildSection1Level();
    ShadowWall shadowWall;
    AABB safeZone = getSection1SafeZone();

    Section2Data sec2 = buildSection2();

    Rusher rusher;
    Sentinel sentinel;
    sentinel.pos = Vec3(-8.5f, 1.3f, -20.0f);

    Stalker stalker;
    stalker.waypoints = {
        Vec3(-4.5f, 1.1f, -16.5f),
        Vec3(4.5f, 1.1f, -16.5f),
        Vec3(4.5f, 1.1f, -23.5f),
        Vec3(-4.5f, 1.1f, -23.5f)
    };
    stalker.reset();

    auto resetSection2 = [&]() {
        sec2.reset();
        rusher.reset();
        stalker.reset();
        gPlayer.reset(spawnPos);
        };

    int currentSection = 1;
    bool isHiding = false;
    int activeLockerIndex = -1;
    bool eKeyWasDown = false;
    bool gameCleared = false;

    const Vec3 fogSec1(0.07f, 0.08f, 0.10f); // Cold abandoned facility slate-grey
    const Vec3 fogSec2(0.05f, 0.09f, 0.09f); // Cool industrial teal

    double lastTime = glfwGetTime();

    std::cout << "=== ISOLATION//UNKNOWN ===\n";
    std::cout << "WASD: Move | Shift: Sprint | Space: Jump/Wall-Jump | Ctrl/C: Slide/Crouch | E: Interact/Hide | V: POV | R: Restart | 1/2: Jump Section\n";

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float dt = static_cast<float>(currentTime - lastTime);
        if (dt > 0.05f) dt = 0.05f;
        lastTime = currentTime;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            currentSection = 1;
            isHiding = false;
            gPlayer.reset(spawnPos);
            shadowWall.reset();
            gameCleared = false;
            std::cout << "[SECTION 1] Parkour Escape\n";
        }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
            currentSection = 2;
            isHiding = false;
            resetSection2();
            gameCleared = false;
            std::cout << "[SECTION 2] Exploration — Collect 3 cores, crouch (Ctrl) past Sentinel, hide (E) from Rusher & Stalker!\n";
        }
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
            isHiding = false;
            gameCleared = false;
            if (currentSection == 1) {
                gPlayer.reset(spawnPos);
                shadowWall.reset();
            }
            else {
                resetSection2();
            }
            std::cout << "[RESET] Section " << currentSection << " restarted.\n";
        }

        bool eKeyDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        bool ePressed = eKeyDown && !eKeyWasDown;
        eKeyWasDown = eKeyDown;

        const std::vector<LevelBox>& activeLevel = (currentSection == 1) ? section1Level : sec2.staticLevel;
        bool nearLocker = false;

        if (currentSection == 1) {
            gPlayer.update(window, dt, activeLevel);
            shadowWall.update(dt);

            if (gPlayer.getAABB().overlaps(shadowWall.getAABB()) || gPlayer.pos.y < -10.0f) {
                std::cout << "[FAIL] Resetting Section 1...\n";
                gPlayer.reset(spawnPos);
                shadowWall.reset();
            }
            else if (gPlayer.getAABB().overlaps(safeZone)) {
                currentSection = 2;
                resetSection2();
                std::cout << "[CLEAR] Section 1 complete! Entering Section 2: Exploration.\n";
            }
        }
        else {
            float platDeltaY = sec2.update(dt);
            (void)platDeltaY;

            for (const auto& lk : sec2.lockers) {
                if (lk.isPlayerNear(gPlayer.pos)) {
                    nearLocker = true;
                    break;
                }
            }

            if (ePressed) {
                if (isHiding && activeLockerIndex >= 0) {
                    isHiding = false;
                    const Locker& lk = sec2.lockers[activeLockerIndex];
                    gPlayer.pos = Vec3(lk.pos.x, 0.0f, lk.pos.z) + lk.exitOffset;
                    gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                    std::cout << "[LOCKER] Exited locker.\n";
                }
                else {
                    for (size_t i = 0; i < sec2.lockers.size(); ++i) {
                        if (sec2.lockers[i].isPlayerNear(gPlayer.pos)) {
                            isHiding = true;
                            activeLockerIndex = static_cast<int>(i);
                            gPlayer.pos = Vec3(sec2.lockers[i].pos.x, 0.0f, sec2.lockers[i].pos.z);
                            gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                            std::cout << "[LOCKER] Hidden! Press E to exit.\n";
                            break;
                        }
                    }
                }
            }

            if (!isHiding) {
                AABB platBox = sec2.getMovingPlatformAABB();
                AABB pBox = gPlayer.getAABB();

                bool overPlatXZ = (pBox.min.x < platBox.max.x && pBox.max.x > platBox.min.x) &&
                    (pBox.min.z < platBox.max.z && pBox.max.z > platBox.min.z);

                float distToTop = gPlayer.pos.y - platBox.max.y;
                if (overPlatXZ && distToTop >= -0.35f && distToTop <= 0.15f) {
                    gPlayer.pos.y = platBox.max.y + 0.001f;
                    if (gPlayer.vel.y < 0.0f) gPlayer.vel.y = 0.0f;
                    gPlayer.isGrounded = true;
                }

                gPlayer.update(window, dt, activeLevel);

                for (auto& k : sec2.keys) {
                    if (!k.collected && k.isPlayerNear(gPlayer.pos)) {
                        k.collected = true;
                        std::cout << "[KEY] Collected Energy Core (" << sec2.keysCollected() << "/" << sec2.keys.size() << ")\n";
                        if (sec2.keysCollected() == static_cast<int>(sec2.keys.size())) {
                            sec2.exitUnlocked = true;
                            sec2.staticLevel[sec2.exitDoorIndex].collidable = false;
                            sec2.staticLevel[sec2.exitDoorIndex].color = Vec3(0.18f, 0.72f, 0.35f);
                            std::cout << "[DOOR] All cores collected! Exit blast door is now unlocked!\n";
                        }
                    }
                }

                if (gPlayer.pos.y < sec2.toxicFloorY) {
                    std::cout << "[FAIL] Fell into the toxic pit! Resetting Section 2...\n";
                    resetSection2();
                }

                if (sec2.exitUnlocked && !gameCleared && gPlayer.getAABB().overlaps(sec2.exitZone)) {
                    gameCleared = true;
                    std::cout << "[VICTORY] Escaped Section 2! Press 1 or R to play again.\n";
                }
            }

            if (!gameCleared) {
                if (rusher.update(dt, gPlayer.pos, isHiding)) {
                    std::cout << "[FAIL] Hit by The Rusher! Resetting Section 2...\n";
                    isHiding = false;
                    resetSection2();
                }
                else if (sentinel.checkPlayerCaught(gPlayer.pos, gPlayer.isCrouching, isHiding)) {
                    std::cout << "[FAIL] Caught by The Sentinel! Crouch (Ctrl/C) to sneak past.\n";
                    isHiding = false;
                    resetSection2();
                }
                else if (stalker.update(dt, gPlayer.pos, gPlayer.isCrouching, isHiding)) {
                    std::cout << "[FAIL] Caught by The Stalker! Resetting Section 2...\n";
                    isHiding = false;
                    resetSection2();
                }
            }
        }

        Vec3 fogColor = (currentSection == 1) ? fogSec1 : fogSec2;
        if (currentSection == 2 && rusher.isWarning()) {
            float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(currentTime) * 28.0f);
            fogColor = Vec3(0.05f + pulse * 0.25f, 0.04f, 0.05f);
        }

        glClearColor(fogColor.x, fogColor.y, fogColor.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        Vec3 camPos = gPlayer.getCameraPosition(activeLevel);
        Vec3 target = gPlayer.getEyePosition() + gPlayer.getForward() * (gPlayer.thirdPerson ? 4.0f : 1.0f);
        float aspect = static_cast<float>(gWidth) / static_cast<float>(gHeight);

        shader.setMat4("uProjection", Mat4::perspective(gPlayer.currentFov, aspect, 0.1f, 100.0f));
        shader.setMat4("uView", Mat4::lookAt(camPos, target, gPlayer.getCameraUp()));
        shader.setVec3("uViewPos", camPos);
        shader.setVec3("uFogColor", fogColor);
        shader.setFloat("uFogStart", 8.0f);
        shader.setFloat("uFogEnd", 50.0f);

        drawLevel(activeLevel, box, shader);

        if (currentSection == 1) {
            shadowWall.draw(box, shader);
        }
        else {
            for (size_t i = 0; i < sec2.lockers.size(); ++i) {
                bool near = sec2.lockers[i].isPlayerNear(gPlayer.pos);
                sec2.lockers[i].draw(box, shader, near);
            }
            for (const auto& k : sec2.keys) {
                k.draw(box, shader, static_cast<float>(currentTime));
            }
            rusher.draw(box, shader);
            sentinel.draw(box, shader);
            stalker.draw(box, shader);
        }

        if (!isHiding) {
            gPlayer.drawBody(box, shader);
        }

        hud.begin();

        float crossR = nearLocker ? 0.25f : 0.95f;
        float crossG = nearLocker ? 0.95f : 0.95f;
        float crossB = nearLocker ? 0.95f : 0.95f;
        float crossH = 0.025f;
        float crossW = crossH / aspect;
        hud.drawRect(0.0f, 0.0f, crossW * 1.4f, 0.004f, crossR, crossG, crossB, 0.85f);
        hud.drawRect(0.0f, 0.0f, 0.004f / aspect, crossH * 1.4f, crossR, crossG, crossB, 0.85f);

        if (currentSection == 1) {
            float progress = std::clamp((4.0f - gPlayer.pos.z) / 93.0f, 0.0f, 1.0f);
            hud.drawRect(0.0f, 0.90f, 0.70f, 0.032f, 0.10f, 0.10f, 0.10f, 0.65f);
            hud.drawRect(-0.35f + (progress * 0.35f), 0.90f, progress * 0.70f, 0.020f, 0.20f, 0.85f, 0.40f, 0.90f);

            float wallProg = std::clamp((4.0f - shadowWall.z) / 93.0f, 0.0f, 1.0f);
            hud.drawRect(-0.35f + wallProg * 0.70f, 0.90f, 0.014f, 0.042f, 0.95f, 0.15f, 0.35f, 0.95f);
        }
        else {
            for (int i = 0; i < 3; ++i) {
                float cx = -0.88f + i * 0.08f;
                bool got = (i < sec2.keysCollected());
                if (got) {
                    hud.drawRect(cx, 0.88f, 0.05f, 0.07f, 0.95f, 0.85f, 0.20f, 0.95f);
                }
                else {
                    hud.drawRect(cx, 0.88f, 0.05f, 0.07f, 0.20f, 0.24f, 0.26f, 0.65f);
                }
            }

            if (isHiding) {
                hud.drawRect(-0.85f, 0.0f, 0.30f, 2.0f, 0.02f, 0.03f, 0.04f, 0.75f);
                hud.drawRect(0.85f, 0.0f, 0.30f, 2.0f, 0.02f, 0.03f, 0.04f, 0.75f);
            }

            if (gameCleared) {
                hud.drawRect(0.0f, 0.70f, 0.80f, 0.12f, 0.12f, 0.75f, 0.32f, 0.85f);
            }
        }

        hud.end();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    hud.destroy();
    box.destroy();
    shader.destroy();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}