#pragma comment(lib, "opengl32.lib")

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <string>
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
#include "LevelsExtra.h"

enum GameState {
    STATE_TITLE = 0,
    STATE_PROLOGUE = 1,
    STATE_PLAYING = 2,
    STATE_GAMEOVER = 3,
    STATE_VICTORY = 4
};

int gWidth = 1280;
int gHeight = 720;

Player gPlayer;
bool gFirstMouse = true;
double gLastMouseX = 640.0;
double gLastMouseY = 360.0;
GameState gGameState = STATE_TITLE;

bool gIsHiding = false;
float gLockerBaseYaw = -90.0f;

static float clampFloat(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi ? hi : v);
}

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
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(gWidth, gHeight, "ISOLATION//UNKNOWN", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { glfwDestroyWindow(window); glfwTerminate(); return -1; }

    glEnable(GL_DEPTH_TEST);

    Shader shader;
    if (!shader.init(BASIC_VERT_SHADER, BASIC_FRAG_SHADER)) return -1;
    BoxRenderer box; box.init();
    HUDRenderer hud; if (!hud.init()) return -1;

    const Vec3 spawnPos(0.0f, 0.0f, 4.0f);

    std::vector<LevelBox> level1 = buildSection1Level();
    AABB safeZone1 = getSection1SafeZone();
    Section2Data level2 = buildSection2();
    std::vector<LevelBox> level3 = buildLevel3();
    AABB safeZone3 = getLevel3SafeZone();
    Section2Data level4 = buildLevel4();
    Section2Data level5 = buildLevel5();

    std::vector<DataLog> activeLogs;
    int readingLogIndex = -1;

    ShadowWall shadowWall;
    Rusher rusher;
    Sentinel sentinel1;
    Sentinel sentinel2;
    Stalker stalker;

    int currentLevel = 1;
    int activeLockerIndex = -1;

    float bannerTimer = 0.0f;
    std::string bannerTitle, bannerSub;
    auto showBanner = [&](const std::string& t, const std::string& s) {
        bannerTitle = t; bannerSub = s; bannerTimer = 2.6f;
        };

    auto loadLevel = [&](int lvl) {
        currentLevel = lvl;
        gIsHiding = false;
        activeLockerIndex = -1;
        readingLogIndex = -1;
        gPlayer.reset(spawnPos);
        shadowWall.reset();
        rusher.reset();
        activeLogs = buildDataLogsForLevel(lvl);

        if (lvl == 1) {
            showBanner("SECTOR 01", "CONTAINMENT BREACH");
        }
        else if (lvl == 2) {
            level2.reset();
            sentinel1.pos = Vec3(-8.5f, 1.3f, -20.0f);
            stalker.waypoints = {
                Vec3(-4.5f, 1.1f, -16.5f), Vec3(4.5f, 1.1f, -16.5f),
                Vec3(4.5f, 1.1f, -23.5f), Vec3(-4.5f, 1.1f, -23.5f)
            };
            stalker.reset();
            showBanner("SECTOR 02", "AUXILIARY BAY");
        }
        else if (lvl == 3) {
            showBanner("SECTOR 03", "COLLAPSED CATWALKS");
        }
        else if (lvl == 4) {
            level4.reset();
            sentinel1.pos = Vec3(-5.0f, 1.3f, -15.0f);
            sentinel2.pos = Vec3(5.0f, 1.3f, -22.0f);
            stalker.waypoints = {
                Vec3(-9.0f, 1.1f, -12.0f), Vec3(9.0f, 1.1f, -12.0f),
                Vec3(9.0f, 1.1f, -28.0f), Vec3(-9.0f, 1.1f, -28.0f)
            };
            stalker.reset();
            showBanner("SECTOR 04", "OBSERVATION DECKS");
        }
        else if (lvl == 5) {
            level5.reset();
            sentinel1.pos = Vec3(0.0f, 1.3f, -14.0f);
            stalker.waypoints = {
                Vec3(-6.0f, 1.1f, -6.0f), Vec3(6.0f, 1.1f, -6.0f),
                Vec3(6.0f, 1.1f, -16.0f), Vec3(-6.0f, 1.1f, -16.0f)
            };
            stalker.reset();
            showBanner("SECTOR 05", "CORE EVACUATION");
        }
        };

    const std::string prologueLine1 = "LOG 001 // SUBJECT AWAKE";
    const std::string prologueLine2 = "CONTAINMENT CLEANSE INITIATED";
    const std::string prologueLine3 = "REACH THE SURFACE. DO NOT STOP.";

    bool eWas = false, spaceWas = false, rWas = false, mWas = false;
    float stateTimer = 0.0f;
    double lastTime = glfwGetTime();

    std::cout << "=== ISOLATION//UNKNOWN (5 SECTORS) ===\n";
    std::cout << "Keys 1-5: Jump to Sector | E: Hide / Read Log | R: Restart | M: Menu\n";

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float dt = static_cast<float>(currentTime - lastTime);
        if (dt > 0.05f) dt = 0.05f;
        lastTime = currentTime;
        stateTimer += dt;
        if (bannerTimer > 0.0f) bannerTimer = std::max(0.0f, bannerTimer - dt);

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        bool spacePressed = spaceDown && !spaceWas; spaceWas = spaceDown;
        bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        bool ePressed = eDown && !eWas; eWas = eDown;
        bool rDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        bool rPressed = rDown && !rWas; rWas = rDown;
        bool mDown = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
        bool mPressed = mDown && !mWas; mWas = mDown;

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) { loadLevel(1); gGameState = STATE_PLAYING; }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) { loadLevel(2); gGameState = STATE_PLAYING; }
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) { loadLevel(3); gGameState = STATE_PLAYING; }
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) { loadLevel(4); gGameState = STATE_PLAYING; }
        if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) { loadLevel(5); gGameState = STATE_PLAYING; }

        if (rPressed && gGameState == STATE_PLAYING) { loadLevel(currentLevel); }

        if (gGameState == STATE_TITLE) {
            if (spacePressed) { gGameState = STATE_PROLOGUE; stateTimer = 0.0f; }
        }
        else if (gGameState == STATE_PROLOGUE) {
            if (spacePressed || stateTimer > 7.2f) {
                loadLevel(1);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
        }
        else if (gGameState == STATE_GAMEOVER) {
            if (spacePressed || rPressed) {
                loadLevel(currentLevel);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
        }
        else if (gGameState == STATE_VICTORY) {
            if (rPressed) {
                loadLevel(1);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
            else if (mPressed || spacePressed) {
                loadLevel(1);
                gGameState = STATE_TITLE;
                stateTimer = 0.0f;
            }
        }

        bool isParkour = (currentLevel == 1 || currentLevel == 3);
        Section2Data* activeSec = (currentLevel == 2) ? &level2 : (currentLevel == 4) ? &level4 : (currentLevel == 5) ? &level5 : nullptr;
        const std::vector<LevelBox>& activeLevel =
            (currentLevel == 1) ? level1 :
            (currentLevel == 3) ? level3 :
            (activeSec ? activeSec->staticLevel : level1);

        bool nearLocker = false;
        int nearLogIndex = -1;

        if (gGameState == STATE_PLAYING) {
            if (isParkour) {
                gPlayer.update(window, dt, activeLevel);
                float wallSpeedMult = (currentLevel == 3) ? 1.25f : 1.0f;
                shadowWall.update(dt * wallSpeedMult);

                AABB sz = (currentLevel == 1) ? safeZone1 : safeZone3;
                if (gPlayer.getAABB().overlaps(shadowWall.getAABB()) || gPlayer.pos.y < -10.0f) {
                    gGameState = STATE_GAMEOVER; stateTimer = 0.0f;
                }
                else if (gPlayer.getAABB().overlaps(sz)) {
                    loadLevel(currentLevel + 1);
                }
            }
            else if (activeSec) {
                activeSec->update(dt);

                for (size_t i = 0; i < activeLogs.size(); ++i) {
                    if (activeLogs[i].isPlayerNear(gPlayer.pos)) { nearLogIndex = static_cast<int>(i); break; }
                }
                for (const auto& lk : activeSec->lockers) {
                    if (lk.isPlayerNear(gPlayer.pos)) { nearLocker = true; break; }
                }

                if (ePressed) {
                    if (readingLogIndex >= 0) {
                        readingLogIndex = -1;
                    }
                    else if (gIsHiding && activeLockerIndex >= 0) {
                        gIsHiding = false;
                        const Locker& lk = activeSec->lockers[activeLockerIndex];
                        gPlayer.pos = Vec3(lk.pos.x, 0.0f, lk.pos.z) + lk.exitOffset;
                        gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                        activeLockerIndex = -1;
                    }
                    else if (nearLogIndex >= 0) {
                        readingLogIndex = nearLogIndex;
                        activeLogs[nearLogIndex].read = true;
                    }
                    else {
                        for (size_t i = 0; i < activeSec->lockers.size(); ++i) {
                            if (activeSec->lockers[i].isPlayerNear(gPlayer.pos)) {
                                gIsHiding = true;
                                activeLockerIndex = static_cast<int>(i);
                                const Locker& lk = activeSec->lockers[i];
                                Vec3 outDir = Vec3::normalize(lk.exitOffset);
                                gPlayer.pos = Vec3(lk.pos.x, 0.0f, lk.pos.z);
                                gPlayer.vel = Vec3(0.0f, 0.0f, 0.0f);
                                gLockerBaseYaw = std::atan2(outDir.z, outDir.x) * (180.0f / PI);
                                gPlayer.yaw = gLockerBaseYaw;
                                gPlayer.pitch = 0.0f;
                                break;
                            }
                        }
                    }
                }

                if (!gIsHiding && readingLogIndex < 0) {
                    if (currentLevel == 2) {
                        AABB platBox = activeSec->getMovingPlatformAABB();
                        AABB pBox = gPlayer.getAABB();
                        bool overPlatXZ = (pBox.min.x < platBox.max.x && pBox.max.x > platBox.min.x) &&
                            (pBox.min.z < platBox.max.z && pBox.max.z > platBox.min.z);
                        float distToTop = gPlayer.pos.y - platBox.max.y;
                        if (overPlatXZ && distToTop >= -0.35f && distToTop <= 0.15f) {
                            gPlayer.pos.y = platBox.max.y + 0.001f;
                            if (gPlayer.vel.y < 0.0f) gPlayer.vel.y = 0.0f;
                            gPlayer.isGrounded = true;
                        }
                    }

                    gPlayer.update(window, dt, activeLevel);

                    for (auto& k : activeSec->keys) {
                        if (!k.collected && k.isPlayerNear(gPlayer.pos)) {
                            k.collected = true;
                            if (activeSec->keysCollected() == static_cast<int>(activeSec->keys.size())) {
                                activeSec->exitUnlocked = true;
                                activeSec->staticLevel[activeSec->exitDoorIndex].collidable = false;
                                activeSec->staticLevel[activeSec->exitDoorIndex].color = Vec3(0.18f, 0.72f, 0.35f);
                            }
                        }
                    }

                    if (gPlayer.pos.y < activeSec->toxicFloorY) {
                        gGameState = STATE_GAMEOVER; stateTimer = 0.0f;
                    }
                    if (activeSec->exitUnlocked && gPlayer.getAABB().overlaps(activeSec->exitZone)) {
                        if (currentLevel < 5) loadLevel(currentLevel + 1);
                        else { gGameState = STATE_VICTORY; stateTimer = 0.0f; }
                    }
                }

                if (currentLevel == 5 && activeSec->exitUnlocked) {
                    shadowWall.update(dt * 1.15f);
                    if (gPlayer.getAABB().overlaps(shadowWall.getAABB())) {
                        gGameState = STATE_GAMEOVER; stateTimer = 0.0f;
                    }
                }

                if (gGameState == STATE_PLAYING && readingLogIndex < 0) {
                    bool caught = rusher.update(dt, gPlayer.pos, gIsHiding)
                        || sentinel1.checkPlayerCaught(gPlayer.pos, gPlayer.isCrouching, gIsHiding)
                        || (currentLevel == 4 && sentinel2.checkPlayerCaught(gPlayer.pos, gPlayer.isCrouching, gIsHiding))
                        || stalker.update(dt, gPlayer.pos, gPlayer.isCrouching, gIsHiding, &activeLevel);
                    if (caught) {
                        gIsHiding = false; activeLockerIndex = -1;
                        gGameState = STATE_GAMEOVER; stateTimer = 0.0f;
                    }
                }
            }
        }

        Vec3 fogColor = isParkour ? Vec3(0.07f, 0.08f, 0.10f) :
            (currentLevel == 5 ? Vec3(0.09f, 0.05f, 0.06f) : Vec3(0.05f, 0.09f, 0.09f));
        if (!isParkour && (rusher.isWarning() || stalker.isAlert()) && gGameState == STATE_PLAYING) {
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

        if (gGameState == STATE_TITLE || gGameState == STATE_PROLOGUE) {
            float sway = std::sin(static_cast<float>(currentTime) * 0.35f) * 1.1f;
            camPos = Vec3(sway, 2.6f, 6.5f);
            target = Vec3(0.0f, 1.4f, -20.0f);
            camUp = Vec3(0.0f, 1.0f, 0.0f);
            fov = 68.0f;
        }
        else if (gIsHiding && activeLockerIndex >= 0 && activeSec) {
            const Locker& lk = activeSec->lockers[activeLockerIndex];
            Vec3 outDir = Vec3::normalize(lk.exitOffset);
            float t = static_cast<float>(currentTime);
            Vec3 sideDir = Vec3::normalize(Vec3::cross(outDir, Vec3(0.0f, 1.0f, 0.0f)));
            camPos = Vec3(lk.pos.x, 1.55f + std::sin(t * 2.1f) * 0.022f, lk.pos.z) + outDir * 0.35f + sideDir * (std::sin(t * 1.05f) * 0.014f);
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

        if (isParkour) {
            shadowWall.draw(box, shader);
        }
        else if (activeSec) {
            for (size_t i = 0; i < activeSec->lockers.size(); ++i) {
                if (gIsHiding && static_cast<int>(i) == activeLockerIndex) continue;
                activeSec->lockers[i].draw(box, shader, activeSec->lockers[i].isPlayerNear(gPlayer.pos));
            }
            for (const auto& k : activeSec->keys) k.draw(box, shader, static_cast<float>(currentTime));
            for (size_t i = 0; i < activeLogs.size(); ++i) {
                activeLogs[i].draw(box, shader, static_cast<float>(currentTime), static_cast<int>(i) == nearLogIndex);
            }
            rusher.draw(box, shader);
            sentinel1.draw(box, shader);
            if (currentLevel == 4) sentinel2.draw(box, shader);
            stalker.draw(box, shader);
            if (currentLevel == 5 && activeSec->exitUnlocked) shadowWall.draw(box, shader);
        }

        if (!gIsHiding && gGameState != STATE_TITLE && gGameState != STATE_PROLOGUE) {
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
        else if (gGameState == STATE_PROLOGUE) {
            hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.01f, 0.02f, 0.03f, 0.90f);
            hud.drawRect(0.0f, 0.42f, 1.48f, 0.008f, 0.18f, 0.92f, 1.00f, 0.65f);
            hud.drawRect(0.0f, -0.32f, 1.48f, 0.008f, 0.18f, 0.92f, 1.00f, 0.65f);
            size_t totalChars = static_cast<size_t>(stateTimer * 18.0f);
            size_t n1 = std::min(totalChars, prologueLine1.size());
            size_t rem = (totalChars > prologueLine1.size()) ? (totalChars - prologueLine1.size()) : 0;
            size_t n2 = std::min(rem, prologueLine2.size());
            rem = (rem > prologueLine2.size()) ? (rem - prologueLine2.size()) : 0;
            size_t n3 = std::min(rem, prologueLine3.size());
            hud.drawText(prologueLine1.substr(0, n1), 0.0f, 0.20f, 0.012f, aspect, 0.18f, 0.92f, 1.00f, 0.95f);
            hud.drawText(prologueLine2.substr(0, n2), 0.0f, 0.02f, 0.011f, aspect, 0.95f, 0.35f, 0.35f, 0.95f);
            hud.drawText(prologueLine3.substr(0, n3), 0.0f, -0.14f, 0.011f, aspect, 0.90f, 0.96f, 1.00f, 0.95f);
            float blink = 0.55f + 0.45f * std::sin(static_cast<float>(currentTime) * 4.5f);
            hud.drawText("[SPACE] SKIP", 0.0f, -0.58f, 0.008f, aspect, 0.65f, 0.78f, 0.85f, blink);
        }
        else {
            if (!gIsHiding && gGameState == STATE_PLAYING) {
                float horizSpeed = std::sqrt(gPlayer.vel.x * gPlayer.vel.x + gPlayer.vel.z * gPlayer.vel.z);
                float speedIntensity = clampFloat((horizSpeed - 6.5f) / 6.0f, 0.0f, 1.0f);
                if (gPlayer.isWallRunning) hud.drawSpeedLines(std::max(speedIntensity, 0.75f), static_cast<float>(currentTime), 0.72f, 0.35f, 1.00f);
                else if (speedIntensity > 0.05f) hud.drawSpeedLines(speedIntensity, static_cast<float>(currentTime), 0.18f, 0.92f, 1.00f);
            }

            float crossH = 0.025f, crossW = crossH / aspect;
            bool highlight = (nearLocker || nearLogIndex >= 0);
            hud.drawRect(0.0f, 0.0f, crossW * 1.4f, 0.004f, highlight ? 0.25f : 0.95f, 0.95f, 0.95f, 0.85f);
            hud.drawRect(0.0f, 0.0f, 0.004f / aspect, crossH * 1.4f, highlight ? 0.25f : 0.95f, 0.95f, 0.95f, 0.85f);

            if (isParkour) {
                float levelLen = (currentLevel == 3) ? 466.0f : 279.0f;
                float progress = clampFloat((4.0f - gPlayer.pos.z) / levelLen, 0.0f, 1.0f);
                hud.drawRect(0.0f, 0.90f, 0.70f, 0.032f, 0.10f, 0.10f, 0.10f, 0.65f);
                hud.drawRect(-0.35f + (progress * 0.35f), 0.90f, progress * 0.70f, 0.020f, 0.20f, 0.85f, 0.40f, 0.90f);
                float wallProg = clampFloat((4.0f - shadowWall.z) / levelLen, 0.0f, 1.0f);
                hud.drawRect(-0.35f + wallProg * 0.70f, 0.90f, 0.014f, 0.042f, 0.95f, 0.15f, 0.35f, 0.95f);
            }
            else if (activeSec) {
                int totalKeys = static_cast<int>(activeSec->keys.size());
                for (int i = 0; i < totalKeys; ++i) {
                    float cx = -0.88f + i * 0.08f;
                    bool got = (i < activeSec->keysCollected());
                    hud.drawRect(cx, 0.88f, 0.05f, 0.07f, got ? 0.95f : 0.20f, got ? 0.85f : 0.24f, got ? 0.20f : 0.26f, got ? 0.95f : 0.65f);
                }

                if (readingLogIndex >= 0 && readingLogIndex < static_cast<int>(activeLogs.size())) {
                    const DataLog& lg = activeLogs[readingLogIndex];
                    hud.drawRect(0.0f, 0.0f, 1.38f, 0.44f, 0.02f, 0.04f, 0.06f, 0.88f);
                    hud.drawRect(0.0f, 0.22f, 1.38f, 0.010f, 0.18f, 0.92f, 1.00f, 0.95f);
                    hud.drawText(lg.title, 0.0f, 0.11f, 0.011f, aspect, 0.18f, 0.92f, 1.00f, 1.0f);
                    hud.drawText(lg.line1, 0.0f, -0.01f, 0.009f, aspect, 0.90f, 0.96f, 1.00f, 0.95f);
                    hud.drawText(lg.line2, 0.0f, -0.10f, 0.009f, aspect, 0.90f, 0.96f, 1.00f, 0.95f);
                    hud.drawText("[E] CLOSE", 0.0f, -0.18f, 0.007f, aspect, 0.65f, 0.80f, 0.88f, 0.90f);
                }
                else if (nearLogIndex >= 0 && !gIsHiding && gGameState == STATE_PLAYING) {
                    hud.drawRect(0.0f, -0.78f, 0.44f, 0.075f, 0.18f, 0.92f, 1.00f, 0.75f);
                    hud.drawRect(0.0f, -0.78f, 0.41f, 0.055f, 0.03f, 0.05f, 0.07f, 0.90f);
                    hud.drawText("[E] READ LOG", 0.0f, -0.78f, 0.009f, aspect, 0.18f, 0.92f, 1.00f, 0.95f);
                }
                else if (nearLocker && !gIsHiding && gGameState == STATE_PLAYING) {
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

            if (bannerTimer > 0.0f && gGameState == STATE_PLAYING) {
                float a = std::min(1.0f, bannerTimer * 1.4f);
                hud.drawRect(0.0f, 0.54f, 1.05f, 0.18f, 0.02f, 0.04f, 0.06f, 0.72f * a);
                hud.drawRect(0.0f, 0.63f, 1.05f, 0.008f, 0.18f, 0.92f, 1.00f, 0.90f * a);
                hud.drawText(bannerTitle, 0.0f, 0.57f, 0.013f, aspect, 0.18f, 0.92f, 1.00f, a);
                hud.drawText(bannerSub, 0.0f, 0.49f, 0.009f, aspect, 0.90f, 0.96f, 1.00f, 0.90f * a);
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