#pragma comment(lib, "opengl32.lib")

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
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
    STATE_HOW_TO_PLAY = 1,
    STATE_STAGE_SELECT = 2,
    STATE_PROLOGUE = 3,
    STATE_PLAYING = 4,
    STATE_GAMEOVER = 5,
    STATE_VICTORY = 6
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

    // --- Checkpoints, Timer, Score & Progression ---
    int currentCheckpoint = 0; // 0 = start, 1 = Act 2, 2 = Act 3
    Vec3 checkpointPos = spawnPos;
    float checkpointWallZ = 14.0f;
    float runTimer = 0.0f;
    int gScore = 0;
    int gUnlockedSector = 1;       // Sector 1 unlocked by default; clears unlock 2..5
    bool gConfirmReset = false;    // Confirmation overlay for lower-right RESET button

    float bannerTimer = 0.0f;
    std::string bannerTitle, bannerSub;
    auto showBanner = [&](const std::string& t, const std::string& s) {
        bannerTitle = t; bannerSub = s; bannerTimer = 2.6f;
        };

    auto loadLevel = [&](int lvl, bool keepCheckpoint = false) {
        currentLevel = lvl;
        gIsHiding = false;
        activeLockerIndex = -1;
        readingLogIndex = -1;

        if (!keepCheckpoint) {
            currentCheckpoint = 0;
            checkpointPos = spawnPos;
            checkpointWallZ = shadowWall.startZ;
        }

        gPlayer.reset(keepCheckpoint ? checkpointPos : spawnPos);
        shadowWall.reset();
        if (keepCheckpoint) {
            shadowWall.z = checkpointWallZ;
        }
        rusher.reset();
        activeLogs = buildDataLogsForLevel(lvl);

        if (lvl == 1) {
            showBanner(keepCheckpoint ? "CHECKPOINT" : "SECTOR 01",
                keepCheckpoint ? "RESUMING RUN" : "CONTAINMENT BREACH");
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
            showBanner(keepCheckpoint ? "CHECKPOINT" : "SECTOR 03",
                keepCheckpoint ? "RESUMING RUN" : "COLLAPSED CATWALKS");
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

    bool eWas = false, spaceWas = false, rWas = false, mWas = false, hWas = false;
    bool sWas = false, yWas = false, nWas = false;
    float stateTimer = 0.0f;
    double lastTime = glfwGetTime();

    // --- Debug Overlay / FPS Counter tracking (outside the while loop) ---
    double fpsLastTime = glfwGetTime();
    int frameCount = 0;
    float currentFPS = 0.0f;
    bool showDebugOverlay = true;
    bool prevInsertPressed = false;

    std::cout << "=== ISOLATION//UNKNOWN (5 SECTORS) ===\n";
    std::cout << "H: How to Play | S: Stage Select | Keys 1-5: Jump to Sector | E: Hide / Read Log | R: Restart | M: Menu | INSERT: Toggle Debug\n";

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float dt = static_cast<float>(currentTime - lastTime);
        if (dt > 0.05f) dt = 0.05f;
        lastTime = currentTime;
        stateTimer += dt;
        if (bannerTimer > 0.0f) bannerTimer = std::max(0.0f, bannerTimer - dt);

        if (gGameState == STATE_PLAYING && readingLogIndex < 0) {
            runTimer += dt;
        }

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        // --- Toggle Debug Overlay with INSERT key ---
        bool insertPressed = (glfwGetKey(window, GLFW_KEY_INSERT) == GLFW_PRESS);
        if (insertPressed && !prevInsertPressed) {
            showDebugOverlay = !showDebugOverlay;
            if (!showDebugOverlay) {
                glfwSetWindowTitle(window, "ISOLATION//UNKNOWN");
            }
        }
        prevInsertPressed = insertPressed;

        // --- FPS Calculation using glfwGetTime() directly ---
        frameCount++;
        double fpsNow = glfwGetTime();
        double fpsElapsed = fpsNow - fpsLastTime;
        if (fpsElapsed >= 0.25) {
            currentFPS = static_cast<float>(frameCount / fpsElapsed);
            frameCount = 0;
            fpsLastTime = fpsNow;

            if (showDebugOverlay) {
                char titleBuf[160];
                snprintf(titleBuf, sizeof(titleBuf),
                    "ISOLATION//UNKNOWN | LVL %d | FPS: %.0f | DT: %.4fs | POS: (%.1f, %.1f, %.1f) | [INS] Hide",
                    currentLevel, currentFPS, dt,
                    gPlayer.pos.x, gPlayer.pos.y, gPlayer.pos.z);
                glfwSetWindowTitle(window, titleBuf);
            }
        }

        bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        bool spacePressed = spaceDown && !spaceWas; spaceWas = spaceDown;
        bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        bool ePressed = eDown && !eWas; eWas = eDown;
        bool rDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        bool rPressed = rDown && !rWas; rWas = rDown;
        bool mDown = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
        bool mPressed = mDown && !mWas; mWas = mDown;
        bool hDown = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        bool hPressed = hDown && !hWas; hWas = hDown;
        bool sDown = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        bool sPressed = sDown && !sWas; sWas = sDown;
        bool yDown = glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS;
        bool yPressed = yDown && !yWas; yWas = yDown;
        bool nDown = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
        bool nPressed = nDown && !nWas; nWas = nDown;

        // Debug quick-jump keys during gameplay
        if (gGameState == STATE_PLAYING) {
            if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) { loadLevel(1, false); }
            if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) { loadLevel(2, false); }
            if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) { loadLevel(3, false); }
            if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) { loadLevel(4, false); }
            if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) { loadLevel(5, false); }
            if (rPressed) { loadLevel(currentLevel, false); }
        }

        if (gGameState == STATE_TITLE) {
            if (hPressed) { gGameState = STATE_HOW_TO_PLAY; stateTimer = 0.0f; }
            else if (sPressed) { gGameState = STATE_STAGE_SELECT; gConfirmReset = false; stateTimer = 0.0f; }
            else if (spacePressed) { gGameState = STATE_PROLOGUE; stateTimer = 0.0f; }
        }
        else if (gGameState == STATE_HOW_TO_PLAY) {
            if (spacePressed) { gGameState = STATE_PROLOGUE; stateTimer = 0.0f; }
            else if (sPressed) { gGameState = STATE_STAGE_SELECT; gConfirmReset = false; stateTimer = 0.0f; }
            else if (hPressed || mPressed) { gGameState = STATE_TITLE; stateTimer = 0.0f; }
        }
        else if (gGameState == STATE_STAGE_SELECT) {
            if (gConfirmReset) {
                if (yPressed) {
                    gUnlockedSector = 1;
                    gScore = 0;
                    gConfirmReset = false;
                }
                else if (nPressed || mPressed) {
                    gConfirmReset = false;
                }
            }
            else {
                if (rPressed) {
                    gConfirmReset = true;
                }
                else if (mPressed || hPressed) {
                    gGameState = STATE_TITLE;
                    stateTimer = 0.0f;
                }
                else {
                    for (int k = 1; k <= 5; ++k) {
                        if (glfwGetKey(window, GLFW_KEY_0 + k) == GLFW_PRESS && k <= gUnlockedSector) {
                            runTimer = 0.0f;
                            loadLevel(k, false);
                            gGameState = STATE_PLAYING;
                            gFirstMouse = true;
                            stateTimer = 0.0f;
                            break;
                        }
                    }
                }
            }
        }
        else if (gGameState == STATE_PROLOGUE) {
            if (spacePressed || stateTimer > 7.2f) {
                runTimer = 0.0f;
                gScore = 0;
                loadLevel(1, false);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
        }
        else if (gGameState == STATE_GAMEOVER) {
            if (spacePressed || rPressed) {
                bool useCP = (spacePressed && !rPressed && currentCheckpoint > 0 && (currentLevel == 1 || currentLevel == 3));
                loadLevel(currentLevel, useCP);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
        }
        else if (gGameState == STATE_VICTORY) {
            if (rPressed) {
                runTimer = 0.0f;
                gScore = 0;
                loadLevel(1, false);
                gGameState = STATE_PLAYING;
                gFirstMouse = true;
                stateTimer = 0.0f;
            }
            else if (mPressed || spacePressed) {
                runTimer = 0.0f;
                gScore = 0;
                loadLevel(1, false);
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

                // --- Checkpoint triggers for 3-act parkour courses ---
                if (currentLevel == 1) {
                    if (currentCheckpoint < 1 && gPlayer.pos.z <= -90.0f) {
                        currentCheckpoint = 1;
                        checkpointPos = Vec3(0.0f, 0.5f, -90.0f);
                        checkpointWallZ = -72.0f;
                        gScore += 100;
                        showBanner("CHECKPOINT 01", "ACT 2 REACHED");
                    }
                    else if (currentCheckpoint < 2 && gPlayer.pos.z <= -185.0f) {
                        currentCheckpoint = 2;
                        checkpointPos = Vec3(0.0f, 0.5f, -185.0f);
                        checkpointWallZ = -167.0f;
                        gScore += 100;
                        showBanner("CHECKPOINT 02", "FINAL SPRINT");
                    }
                }
                else if (currentLevel == 3) {
                    if (currentCheckpoint < 1 && gPlayer.pos.z <= -152.0f) {
                        currentCheckpoint = 1;
                        checkpointPos = Vec3(0.0f, 1.0f, -152.0f);
                        checkpointWallZ = -132.0f;
                        gScore += 100;
                        showBanner("CHECKPOINT 01", "ACT 2 REACHED");
                    }
                    else if (currentCheckpoint < 2 && gPlayer.pos.z <= -312.0f) {
                        currentCheckpoint = 2;
                        checkpointPos = Vec3(0.0f, 1.0f, -312.0f);
                        checkpointWallZ = -292.0f;
                        gScore += 100;
                        showBanner("CHECKPOINT 02", "FINAL GAUNTLET");
                    }
                }

                AABB sz = (currentLevel == 1) ? safeZone1 : safeZone3;
                if (gPlayer.getAABB().overlaps(shadowWall.getAABB()) || gPlayer.pos.y < -10.0f) {
                    gGameState = STATE_GAMEOVER; stateTimer = 0.0f;
                }
                else if (gPlayer.getAABB().overlaps(sz)) {
                    gScore += 250;
                    if (currentLevel + 1 > gUnlockedSector && currentLevel < 5) {
                        gUnlockedSector = currentLevel + 1;
                    }
                    loadLevel(currentLevel + 1, false);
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
                        if (!activeLogs[nearLogIndex].read) gScore += 50;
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
                            gScore += 150;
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
                        gScore += 300;
                        if (currentLevel + 1 > gUnlockedSector && currentLevel < 5) {
                            gUnlockedSector = currentLevel + 1;
                        }
                        if (currentLevel < 5) loadLevel(currentLevel + 1, false);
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

        if (gGameState == STATE_TITLE || gGameState == STATE_HOW_TO_PLAY ||
            gGameState == STATE_STAGE_SELECT || gGameState == STATE_PROLOGUE) {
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

        if (!gIsHiding && gGameState != STATE_TITLE && gGameState != STATE_HOW_TO_PLAY &&
            gGameState != STATE_STAGE_SELECT && gGameState != STATE_PROLOGUE) {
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
            hud.drawText("[H] HOW TO PLAY", 0.0f, -0.46f, 0.008f, aspect, 0.65f, 0.85f, 0.95f, 0.85f);
            hud.drawText("[S] STAGE SELECT", 0.0f, -0.56f, 0.008f, aspect, 0.65f, 0.85f, 0.95f, 0.85f);
        }
        else if (gGameState == STATE_HOW_TO_PLAY) {
            hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.01f, 0.02f, 0.04f, 0.88f);
            hud.drawRect(0.0f, 0.72f, 1.62f, 0.010f, 0.18f, 0.92f, 1.00f, 0.95f);
            hud.drawText("HOW TO PLAY // VISUAL GUIDE", 0.0f, 0.62f, 0.014f, aspect, 0.18f, 0.92f, 1.00f, 1.0f);
            hud.drawRect(0.0f, 0.52f, 1.62f, 0.006f, 0.18f, 0.92f, 1.00f, 0.55f);

            // LEFT CARD: CONTROLS
            hud.drawRect(-0.43f, 0.06f, 0.76f, 0.76f, 0.03f, 0.06f, 0.09f, 0.90f);
            hud.drawRect(-0.43f, 0.44f, 0.76f, 0.008f, 0.18f, 0.92f, 1.00f, 0.85f);
            hud.drawText("CONTROLS", -0.43f, 0.36f, 0.010f, aspect, 0.18f, 0.92f, 1.00f, 0.95f);

            hud.drawText("WASD    MOVE / SPRINT", -0.43f, 0.22f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
            hud.drawText("SPACE   JUMP / WALL-RUN", -0.43f, 0.12f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
            hud.drawText("CTRL    CROUCH / SLIDE", -0.43f, 0.02f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
            hud.drawText("E       HIDE / READ LOG", -0.43f, -0.08f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
            hud.drawText("R       RESTART SECTOR", -0.43f, -0.18f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);
            hud.drawText("INS     TOGGLE FPS/POS", -0.43f, -0.28f, 0.007f, aspect, 0.20f, 0.95f, 0.45f, 0.92f);

            // RIGHT CARD: THREATS & VISUAL CUES
            hud.drawRect(0.43f, 0.06f, 0.76f, 0.76f, 0.03f, 0.06f, 0.09f, 0.90f);
            hud.drawRect(0.43f, 0.44f, 0.76f, 0.008f, 0.95f, 0.35f, 0.25f, 0.85f);
            hud.drawText("THREATS & CUES", 0.43f, 0.36f, 0.010f, aspect, 0.95f, 0.55f, 0.35f, 0.95f);

            hud.drawRect(0.14f, 0.22f, 0.045f, 0.045f, 0.75f, 0.10f, 0.45f, 0.95f);
            hud.drawText("SHADOW WALL : KEEP MOVING", 0.47f, 0.22f, 0.0065f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);

            hud.drawRect(0.14f, 0.10f, 0.045f, 0.045f, 1.00f, 0.62f, 0.12f, 0.95f);
            hud.drawText("AMBER RING  : CROUCH INSIDE", 0.47f, 0.10f, 0.0065f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);

            hud.drawRect(0.14f, -0.02f, 0.045f, 0.045f, 0.18f, 0.90f, 0.98f, 0.95f);
            hud.drawText("VISION CONE : AVOID / HIDE", 0.47f, -0.02f, 0.0065f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);

            hud.drawRect(0.14f, -0.14f, 0.045f, 0.045f, 0.95f, 0.85f, 0.20f, 0.95f);
            hud.drawText("KEY CORES   : UNLOCK EXIT", 0.47f, -0.14f, 0.0065f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);

            hud.drawRect(0.14f, -0.26f, 0.045f, 0.045f, 0.20f, 0.85f, 0.40f, 0.95f);
            hud.drawText("GREEN ZONE  : GOAL / NEXT", 0.47f, -0.26f, 0.0065f, aspect, 0.90f, 0.96f, 1.00f, 0.92f);

            // BOTTOM FLOW BAR
            hud.drawRect(0.0f, -0.46f, 1.62f, 0.14f, 0.03f, 0.06f, 0.09f, 0.90f);
            hud.drawText("SECTOR 1 (RUN) > 2 (STEALTH) > 3 (CATWALKS) > 4 (DECKS) > 5 (ESCAPE)",
                0.0f, -0.46f, 0.0065f, aspect, 0.82f, 0.95f, 1.00f, 0.92f);

            float blink = 0.60f + 0.40f * std::sin(static_cast<float>(currentTime) * 4.0f);
            hud.drawText("[SPACE] START      [S] STAGE SELECT      [H / M] BACK",
                0.0f, -0.66f, 0.0080f, aspect, 0.18f, 0.92f, 1.00f, blink);
        }
        else if (gGameState == STATE_STAGE_SELECT) {
            hud.drawRect(0.0f, 0.0f, 2.0f, 2.0f, 0.01f, 0.02f, 0.04f, 0.90f);
            hud.drawRect(0.0f, 0.72f, 1.66f, 0.010f, 0.18f, 0.92f, 1.00f, 0.95f);
            hud.drawText("STAGE SELECT // SECTORS 01 - 05", 0.0f, 0.62f, 0.013f, aspect, 0.18f, 0.92f, 1.00f, 1.0f);
            hud.drawRect(0.0f, 0.52f, 1.66f, 0.006f, 0.18f, 0.92f, 1.00f, 0.50f);

            const char* sectorNames[5] = {
                "CONTAINMENT BREACH",
                "AUXILIARY BAY",
                "COLLAPSED CATWALKS",
                "OBSERVATION DECKS",
                "CORE EVACUATION"
            };
            const char* sectorTypes[5] = {
                "PARKOUR",
                "STEALTH",
                "PARKOUR",
                "STEALTH",
                "ESCAPE"
            };

            for (int i = 0; i < 5; ++i) {
                int num = i + 1;
                bool unlocked = (num <= gUnlockedSector);
                float y = 0.34f - i * 0.19f;

                hud.drawRect(0.0f, y, 1.38f, 0.145f,
                    unlocked ? 0.04f : 0.03f,
                    unlocked ? 0.08f : 0.04f,
                    unlocked ? 0.12f : 0.05f,
                    unlocked ? 0.92f : 0.72f);

                hud.drawRect(-0.68f, y, 0.02f, 0.145f,
                    unlocked ? 0.18f : 0.35f,
                    unlocked ? 0.92f : 0.18f,
                    unlocked ? 1.00f : 0.18f, 0.95f);

                char titleBuf[64];
                snprintf(titleBuf, sizeof(titleBuf), "[%d] SECTOR 0%d // %s", num, num, sectorNames[i]);
                hud.drawText(titleBuf, -0.10f, y + 0.025f, 0.0085f, aspect,
                    unlocked ? 0.92f : 0.45f,
                    unlocked ? 0.97f : 0.48f,
                    unlocked ? 1.00f : 0.50f, 0.95f);

                hud.drawText(sectorTypes[i], -0.45f, y - 0.038f, 0.006f, aspect,
                    unlocked ? 0.18f : 0.40f,
                    unlocked ? 0.88f : 0.40f,
                    unlocked ? 1.00f : 0.40f, 0.90f);

                hud.drawText(unlocked ? "PLAYABLE" : "LOCKED", 0.52f, y, 0.0075f, aspect,
                    unlocked ? 0.20f : 0.85f,
                    unlocked ? 0.95f : 0.25f,
                    unlocked ? 0.45f : 0.25f, 0.95f);
            }

            hud.drawText("[1-5] LAUNCH SECTOR      [M] BACK", -0.32f, -0.72f, 0.008f, aspect, 0.75f, 0.88f, 0.95f, 0.90f);

            // Lower-right RESET PROGRESS button
            hud.drawRect(0.68f, -0.72f, 0.42f, 0.09f, 0.45f, 0.08f, 0.10f, 0.88f);
            hud.drawText("[R] RESET PROGRESS", 0.68f, -0.72f, 0.0065f, aspect, 1.00f, 0.45f, 0.45f, 0.95f);

            // Reset confirmation modal
            if (gConfirmReset) {
                hud.drawRect(0.0f, 0.0f, 1.06f, 0.36f, 0.04f, 0.02f, 0.03f, 0.96f);
                hud.drawRect(0.0f, 0.18f, 1.06f, 0.010f, 0.95f, 0.22f, 0.28f, 0.95f);
                hud.drawText("RESET ALL UNLOCKED SECTORS?", 0.0f, 0.06f, 0.0095f, aspect, 1.00f, 0.85f, 0.85f, 1.0f);
                hud.drawText("[Y] CONFIRM        [N] CANCEL", 0.0f, -0.08f, 0.0085f, aspect, 0.95f, 0.95f, 0.95f, 0.95f);
            }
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

            // Top-Left Timer & Score
            int mins = static_cast<int>(runTimer) / 60;
            int secs = static_cast<int>(runTimer) % 60;
            char timeBuf[32];
            snprintf(timeBuf, sizeof(timeBuf), "TIME %02d:%02d", mins, secs);
            hud.drawText(timeBuf, -0.78f, 0.88f, 0.007f, aspect, 0.90f, 0.96f, 1.00f, 0.90f);

            char scoreBuf[32];
            snprintf(scoreBuf, sizeof(scoreBuf), "SCORE %d", gScore);
            hud.drawText(scoreBuf, -0.78f, 0.81f, 0.007f, aspect, 0.95f, 0.85f, 0.25f, 0.90f);

            // Top-Right Debug Overlay (Toggle with INSERT)
            if (showDebugOverlay) {
                char fpsBuf[32];
                snprintf(fpsBuf, sizeof(fpsBuf), "FPS: %.0f", currentFPS);
                hud.drawRect(0.80f, 0.86f, 0.32f, 0.11f, 0.02f, 0.04f, 0.06f, 0.65f);
                hud.drawText(fpsBuf, 0.80f, 0.88f, 0.007f, aspect, 0.20f, 0.95f, 0.45f, 0.95f);
                hud.drawText("[INS] DEBUG", 0.80f, 0.83f, 0.005f, aspect, 0.65f, 0.80f, 0.88f, 0.85f);
            }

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
                    hud.drawRect(cx, 0.72f, 0.05f, 0.07f, got ? 0.95f : 0.20f, got ? 0.85f : 0.24f, got ? 0.20f : 0.26f, got ? 0.95f : 0.65f);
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
                const char* prompt = (currentCheckpoint > 0 && isParkour) ? "[SPACE] CHECKPOINT  [R] RESTART" : "PRESS SPACE";
                hud.drawText(prompt, 0.0f, -0.22f, 0.009f, aspect, 0.95f, 0.95f, 0.95f, 0.85f * fade);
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