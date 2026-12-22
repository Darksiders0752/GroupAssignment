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

enum GameState {
    STATE_TITLE = 0,
    STATE_PLAYING = 1,
    STATE_GAMEOVER = 2,
    STATE_VICTORY = 3
};

int gWidth = 1280;
int gHeight = 720;

Player gPlayer;
bool gFirstMouse = true;
double gLastMouseX = 640.0;
double gLastMouseY = 360.0;
GameState gGameState = STATE_TITLE;

// Locker peek constraints
bool gIsHiding = false;
float gLockerBaseYaw = -90.0f;

static float wrapAngleDelta(float angle, float base) {
    float diff = angle - base;
    while (diff > 180.0f)  diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    return diff;
}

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

    if (gGameState == STATE_PLAYING) {
        gPlayer.processMouse(xoffset, yoffset);

        // Clamp head turning when peeking out from inside a locker
        if (gIsHiding) {
            float yawOffset = wrapAngleDelta(gPlayer.yaw, gLockerBaseYaw);
            if (yawOffset > 55.0f)  yawOffset = 55.0f;
            if (yawOffset < -55.0f) yawOffset = -55.0f;
            gPlayer.yaw = gLockerBaseYaw + yawOffset;

            if (gPlayer.pitch > 28.0f)  gPlayer.pitch = 28.0f;
            if (gPlayer.pitch < -28.0f) gPlayer.pitch = -28.0f;
        }
    }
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

    auto resetSection1 = [&]() {
        gIsHiding = false;
        gPlayer.reset(spawnPos);
        shadowWall.reset();
        };

    auto resetSection2 = [&]() {
        gIsHiding = false;
        sec2.reset();
        rusher.reset();
        stalker.reset();
        gPlayer.reset(spawnPos);
        };

    int currentSection = 1;
    int activeLockerIndex = -1;
    bool eKeyWasDown = false;
    bool spaceKeyWasDown = false;
    bool rKeyWasDown = false;
    bool mKeyWasDown = false;
    float stateTimer = 0.0f;

    const Vec3 fogSec1(0.07f, 0.08f, 0.10f);
    const Vec3 fogSec2(0.05f, 0.09f, 0.09f);

    double lastTime = glfwGetTime();

    std::cout << "=== ISOLATION//UNKNOWN ===\n";
    std::cout << "WASD: Move | Shift: Sprint | Space: Jump/Wall-Jump | Ctrl/C: Slide/Crouch | E: Interact/Hide | V: POV | R: Restart | 1/2: Jump Section\n";

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float dt = static_cast<float>(currentTime - lastTime);
        if (dt > 0.05f) dt = 0.05f;
        lastTime = currentTime;
        stateTimer += dt;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        bool spacePressed = spaceDown && !spaceKeyWasDown;
        spaceKeyWasDown = spaceDown;

        bool eKeyDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        bool ePressed = eKeyDown && !eKeyWasDown;
        eKeyWasDown = eKeyDown;

        bool rKeyDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        bool rPressed = rKeyDown && !rKeyWasDown;
        rKeyWasDown = rKeyDown;

        bool mKeyDown = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
        bool mPressed = mKeyDown && !mKeyWasDown;
        mKeyWasDown = mKeyDown;

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            currentSection = 1;
            activeLockerIndex = -1;
            resetSection1();
            gGameState = STATE_PLAYING;
            std::cout << "[SECTION 1] Parkour Escape\n";
        }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
            currentSection = 2;
            activeLockerIndex = -1;
            resetSection2();
            gGameState = STATE_PLAYING;
            std::cout << "[SECTION 2] Exploration - Collect 3 cores, crouch (Ctrl) past Sentinel, hide (E) from Rusher & Stalker!\n";
        }

        if (rPressed && gGameState != STATE_VICTORY) {
            activeLockerIndex = -1;
            if (currentSection == 1) resetSection1();
            else resetSection2();
            gGameState = STATE_PLAYING;
            std::cout << "[RESET] Section " << currentSection << " restarted.\n";
        }

        if (gGameState == STATE_TITLE) {
            if (spacePressed) {
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
                std::cout << "[START] Entering Section 1: Parkour Escape\n";
            }
        }
        else if (gGameState == STATE_GAMEOVER) {
            if (spacePressed) {
                activeLockerIndex = -1;
                if (currentSection == 1) resetSection1();
                else resetSection2();
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
        }
        else if (gGameState == STATE_VICTORY) {
            if (rPressed) {
                // Restart from Section 1
                currentSection = 1;
                activeLockerIndex = -1;
                resetSection1();
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
                std::cout << "[RESTART] Starting from Section 1.\n";
            }
            else if (mPressed || spacePressed) {
                // Return to Main Menu (Title Screen)
                currentSection = 1;
                activeLockerIndex = -1;
                resetSection1();
                gGameState = STATE_TITLE;
                stateTimer = 0.0f;
                std::cout << "[MENU] Returned to Title Screen.\n";
            }
        }

        const std::vector<LevelBox>& activeLevel = (currentSection == 1) ? section1Level : sec2.staticLevel;
        bool nearLocker = false;

        if (gGameState == STATE_PLAYING) {
            if (currentSection == 1) {
                gPlayer.update(window, dt, activeLevel);
                shadowWall.update(dt);

                if (gPlayer.getAABB().overlaps(shadowWall.getAABB()) || gPlayer.pos.y < -10.0f) {
                    std::cout << "[FAIL] Caught in Section 1! Press SPACE or R to retry.\n";
                    gGameState = STATE_GAMEOVER;
                    stateTimer = 0.0f;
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
                    if (gIsHiding && activeLockerIndex >= 0) {
                        gIsHiding = false;
                        const Locker& lk = sec2.lockers[activeLockerIndex];
                        gPlayer.pos = Vec3(lk.pos.x, 0.0f, lk.pos.z) + lk.exitOffset;
                        gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                        activeLockerIndex = -1;
                        std::cout << "[LOCKER] Exited locker.\n";
                    }
                    else {
                        for (size_t i = 0; i < sec2.lockers.size(); ++i) {
                            if (sec2.lockers[i].isPlayerNear(gPlayer.pos)) {
                                gIsHiding = true;
                                activeLockerIndex = static_cast<int>(i);
                                const Locker& lk = sec2.lockers[i];

                                Vec3 outDir = Vec3::normalize(lk.exitOffset);
                                gPlayer.pos = Vec3(lk.pos.x, 0.0f, lk.pos.z);
                                gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                                gLockerBaseYaw = std::atan2(outDir.z, outDir.x) * (180.0f / PI);
                                gPlayer.yaw = gLockerBaseYaw;
                                gPlayer.pitch = 0.0f;

                                std::cout << "[LOCKER] Hidden! Peek left/right with mouse. Press E to exit.\n";
                                break;
                            }
                        }
                    }
                }

                if (!gIsHiding) {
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
                        std::cout << "[FAIL] Fell into the toxic pit! Press SPACE or R to retry.\n";
                        gGameState = STATE_GAMEOVER;
                        stateTimer = 0.0f;
                    }

                    if (sec2.exitUnlocked && gPlayer.getAABB().overlaps(sec2.exitZone)) {
                        gGameState = STATE_VICTORY;
                        stateTimer = 0.0f;
                        std::cout << "[VICTORY] Escaped Section 2! Press R to restart or M for Main Menu.\n";
                    }
                }

                if (gGameState == STATE_PLAYING) {
                    if (rusher.update(dt, gPlayer.pos, gIsHiding)) {
                        std::cout << "[FAIL] Hit by The Rusher! Press SPACE or R to retry.\n";
                        gIsHiding = false;
                        activeLockerIndex = -1;
                        gGameState = STATE_GAMEOVER;
                        stateTimer = 0.0f;
                    }
                    else if (sentinel.checkPlayerCaught(gPlayer.pos, gPlayer.isCrouching, gIsHiding)) {
                        std::cout << "[FAIL] Caught by The Sentinel! Press SPACE or R to retry.\n";
                        gIsHiding = false;
                        activeLockerIndex = -1;
                        gGameState = STATE_GAMEOVER;
                        stateTimer = 0.0f;
                    }
                    else if (stalker.update(dt, gPlayer.pos, gPlayer.isCrouching, gIsHiding)) {
                        std::cout << "[FAIL] Caught by The Stalker! Press SPACE or R to retry.\n";
                        gIsHiding = false;
                        activeLockerIndex = -1;
                        gGameState = STATE_GAMEOVER;
                        stateTimer = 0.0f;
                    }
                }
            }
        }

        Vec3 fogColor = (currentSection == 1) ? fogSec1 : fogSec2;
        if (currentSection == 2 && rusher.isWarning() && gGameState == STATE_PLAYING) {
            float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(currentTime) * 28.0f);
            fogColor = Vec3(0.05f + pulse * 0.25f, 0.04f, 0.05f);
        }

        glClearColor(fogColor.x, fogColor.y, fogColor.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        Vec3 camPos = gPlayer.getCameraPosition(activeLevel);
        Vec3 camUp = gPlayer.getCameraUp();
        float fov = gPlayer.currentFov;
        Vec3 target;

        if (gGameState == STATE_TITLE) {
            float sway = std::sin(static_cast<float>(currentTime) * 0.35f) * 1.1f;
            camPos = Vec3(sway, 2.6f, 6.5f);
            target = Vec3(0.0f, 1.4f, -20.0f);
            camUp = Vec3(0.0f, 1.0f, 0.0f);
            fov = 68.0f;
        }
        else if (gIsHiding && activeLockerIndex >= 0) {
            const Locker& lk = sec2.lockers[activeLockerIndex];
            Vec3 outDir = Vec3::normalize(lk.exitOffset);

            float t = static_cast<float>(currentTime);
            float breathY = std::sin(t * 2.1f) * 0.022f;
            float breathSide = std::sin(t * 1.05f) * 0.014f;
            Vec3 sideDir = Vec3::normalize(Vec3::cross(outDir, Vec3(0.0f, 1.0f, 0.0f)));

            camPos = Vec3(lk.pos.x, 1.55f + breathY, lk.pos.z) + outDir * 0.35f + sideDir * breathSide;
            camUp = Vec3(0.0f, 1.0f, 0.0f);
            fov = 65.0f;
            target = camPos + gPlayer.getForward();
        }
        else {
            target = gPlayer.getEyePosition() + gPlayer.getForward() * (gPlayer.thirdPerson ? 4.0f : 1.0f);
        }

        float aspect = static_cast<float>(gWidth) / static_cast<float>(gHeight);

        shader.setMat4("uProjection", Mat4::perspective(fov, aspect, 0.1f, 100.0f));
        shader.setMat4("uView", Mat4::lookAt(camPos, target, camUp));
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
                if (gIsHiding && static_cast<int>(i) == activeLockerIndex) continue;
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

        if (!gIsHiding && gGameState != STATE_TITLE) {
            gPlayer.drawBody(box, shader);
        }

        hud.begin();

        if (gGameState == STATE_TITLE) {
            float pulse = 0.65f + 0.35f * std::sin(static_cast<float>(currentTime) * 3.2f);
            hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.02f, 0.03f, 0.05f, 0.48f);
            hud.drawRect(0.0f, 0.16f, 1.38f, 0.012f, 0.18f, 0.92f, 1.00f, 0.92f);
            hud.drawRect(0.0f, 0.04f, 1.34f, 0.18f, 0.04f, 0.07f, 0.10f, 0.86f);
            hud.drawText("ISOLATION//UNKNOWN", 0.0f, 0.04f, 0.020f, aspect, 0.18f, 0.92f, 1.00f, 1.0f);
            hud.drawRect(0.0f, -0.08f, 1.38f, 0.012f, 0.18f, 0.92f, 1.00f, 0.92f);

            hud.drawRect(0.0f, -0.34f, 0.56f, 0.085f, 0.18f, 0.92f, 1.00f, 0.25f + 0.55f * pulse);
            hud.drawRect(0.0f, -0.34f, 0.52f, 0.065f, 0.03f, 0.05f, 0.07f, 0.90f);
            hud.drawText("PRESS SPACE", 0.0f, -0.34f, 0.010f, aspect, 0.90f, 0.96f, 1.00f, pulse);
        }
        else {
            if (!gIsHiding && gGameState == STATE_PLAYING) {
                float horizSpeed = std::sqrt(gPlayer.vel.x * gPlayer.vel.x + gPlayer.vel.z * gPlayer.vel.z);
                float speedIntensity = std::clamp((horizSpeed - 6.5f) / 6.0f, 0.0f, 1.0f);
                if (gPlayer.isWallRunning) {
                    hud.drawSpeedLines(std::max(speedIntensity, 0.75f), static_cast<float>(currentTime), 0.72f, 0.35f, 1.00f);
                }
                else if (speedIntensity > 0.05f) {
                    hud.drawSpeedLines(speedIntensity, static_cast<float>(currentTime), 0.18f, 0.92f, 1.00f);
                }
            }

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

                if (nearLocker && !gIsHiding && gGameState == STATE_PLAYING) {
                    hud.drawRect(0.0f, -0.78f, 0.32f, 0.075f, 0.18f, 0.92f, 1.00f, 0.75f);
                    hud.drawRect(0.0f, -0.78f, 0.29f, 0.055f, 0.03f, 0.05f, 0.07f, 0.90f);
                    hud.drawText("[E] HIDE", 0.0f, -0.78f, 0.009f, aspect, 0.18f, 0.92f, 1.00f, 0.95f);
                }

                if (gIsHiding) {
                    hud.drawRect(-0.82f, 0.00f, 0.36f, 2.00f, 0.02f, 0.03f, 0.04f, 0.90f);
                    hud.drawRect(0.82f, 0.00f, 0.36f, 2.00f, 0.02f, 0.03f, 0.04f, 0.90f);
                    hud.drawRect(0.00f, 0.80f, 1.64f, 0.40f, 0.02f, 0.03f, 0.04f, 0.90f);
                    hud.drawRect(0.00f, -0.78f, 1.64f, 0.44f, 0.02f, 0.03f, 0.04f, 0.90f);
                    hud.drawRect(0.00f, 0.34f, 1.28f, 0.09f, 0.02f, 0.03f, 0.04f, 0.85f);
                    hud.drawRect(0.00f, -0.32f, 1.28f, 0.09f, 0.02f, 0.03f, 0.04f, 0.85f);

                    hud.drawRect(0.0f, -0.78f, 0.32f, 0.075f, 0.18f, 0.92f, 1.00f, 0.65f);
                    hud.drawRect(0.0f, -0.78f, 0.29f, 0.055f, 0.03f, 0.05f, 0.07f, 0.90f);
                    hud.drawText("[E] EXIT", 0.0f, -0.78f, 0.009f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
                }
            }

            if (gGameState == STATE_GAMEOVER) {
                float fade = std::min(1.0f, stateTimer * 3.0f);
                hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.45f, 0.03f, 0.06f, 0.45f * fade);
                hud.drawRect(0.0f, 0.02f, 1.00f, 0.18f, 0.95f, 0.14f, 0.22f, 0.90f * fade);
                hud.drawRect(0.0f, 0.02f, 0.94f, 0.14f, 0.06f, 0.02f, 0.03f, 0.92f * fade);
                hud.drawText("SIGNAL LOST", 0.0f, 0.02f, 0.019f, aspect, 0.95f, 0.22f, 0.28f, fade);
                hud.drawText("PRESS SPACE", 0.0f, -0.22f, 0.010f, aspect, 0.95f, 0.95f, 0.95f, 0.85f * fade);
            }
            else if (gGameState == STATE_VICTORY) {
                float fade = std::min(1.0f, stateTimer * 2.5f);
                hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.02f, 0.18f, 0.10f, 0.40f * fade);
                hud.drawRect(0.0f, 0.08f, 0.92f, 0.18f, 0.18f, 0.88f, 0.42f, 0.90f * fade);
                hud.drawRect(0.0f, 0.08f, 0.86f, 0.14f, 0.02f, 0.07f, 0.04f, 0.92f * fade);
                hud.drawText("ESCAPED", 0.0f, 0.08f, 0.020f, aspect, 0.22f, 0.95f, 0.48f, fade);

                // Two clear options: Restart (R) or Main Menu (M / Space)
                hud.drawRect(0.0f, -0.18f, 0.72f, 0.08f, 0.02f, 0.07f, 0.04f, 0.82f * fade);
                hud.drawText("[R] RESTART", 0.0f, -0.18f, 0.010f, aspect, 0.90f, 1.00f, 0.94f, 0.95f * fade);

                hud.drawRect(0.0f, -0.30f, 0.72f, 0.08f, 0.02f, 0.07f, 0.04f, 0.82f * fade);
                hud.drawText("[M] MAIN MENU", 0.0f, -0.30f, 0.010f, aspect, 0.18f, 0.92f, 1.00f, 0.95f * fade);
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