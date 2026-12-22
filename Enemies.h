#pragma once
#include <vector>
#include <cmath>
#include <iostream>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"

// ---------------------------------------------------------------------------
// 1. THE RUSHER (Charger Threat)
// Cooldown -> Warning (screen flicker cue) -> High-speed charge down Z
// Counterplay: Hide inside a locker (press E) before it sweeps through.
// ---------------------------------------------------------------------------
struct Rusher {
    enum State { COOLDOWN, WARNING, CHARGING };
    State state = COOLDOWN;

    float timer = 10.0f;       // Initial delay before first warning
    float cooldownTime = 16.0f;
    float warningTime = 2.5f;

    Vec3 pos{ 0.0f, 1.5f, 18.0f };
    float startZ = 18.0f;
    float endZ = -48.0f;
    float chargeSpeed = 28.0f;
    Vec3 size{ 2.6f, 2.8f, 2.6f };

    void reset() {
        state = COOLDOWN;
        timer = 10.0f;
        pos = { 0.0f, 1.5f, startZ };
    }

    bool isWarning() const { return state == WARNING; }

    bool update(float dt, const Vec3& playerPos, bool playerHiding) {
        if (state == COOLDOWN) {
            timer -= dt;
            if (timer <= 0.0f) {
                state = WARNING;
                timer = warningTime;
                pos.z = startZ;
                std::cout << "[RUSHER] WARNING! Flicker detected — get into a locker (E)!\n";
            }
        }
        else if (state == WARNING) {
            timer -= dt;
            if (timer <= 0.0f) {
                state = CHARGING;
                std::cout << "[RUSHER] Incoming charge!\n";
            }
        }
        else if (state == CHARGING) {
            pos.z -= chargeSpeed * dt;

            if (!playerHiding) {
                Vec3 half = size * 0.5f;
                AABB rBox{ pos - half, pos + half };
                AABB pBox{
                    { playerPos.x - 0.35f, playerPos.y, playerPos.z - 0.35f },
                    { playerPos.x + 0.35f, playerPos.y + 1.8f, playerPos.z + 0.35f }
                };
                if (rBox.overlaps(pBox)) {
                    return true;
                }
            }

            if (pos.z < endZ) {
                state = COOLDOWN;
                timer = cooldownTime;
                pos.z = startZ;
            }
        }
        return false;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        if (state != CHARGING) return;
        box.draw(shader, pos, size, Vec3(0.95f, 0.08f, 0.12f));
        box.draw(shader, pos, size * 0.72f, Vec3(0.15f, 0.02f, 0.04f));
    }
};

// ---------------------------------------------------------------------------
// 2. THE SENTINEL (Stationary Blocker)
// Draws a floor detection radius indicator (outer = standing, inner = crouch).
// Counterplay: Crouch-sneak (Ctrl/C) lowers detection radius so you can slip past.
// ---------------------------------------------------------------------------
struct Sentinel {
    Vec3 pos{ 0.0f, 1.3f, 0.0f };
    Vec3 size{ 1.1f, 2.6f, 1.1f };
    float standDetectRadius = 3.2f;
    float crouchDetectRadius = 1.4f;

    bool checkPlayerCaught(const Vec3& playerPos, bool playerCrouching, bool playerHiding) const {
        if (playerHiding) return false;
        float dist = Vec3::length(Vec3(playerPos.x - pos.x, 0.0f, playerPos.z - pos.z));
        float threshold = playerCrouching ? crouchDetectRadius : standDetectRadius;
        return dist < threshold && std::fabs(playerPos.y - (pos.y - size.y * 0.5f)) < 1.5f;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        // Tall dark-slate turret body
        box.draw(shader, pos, size, Vec3(0.16f, 0.14f, 0.22f));
        // Glowing amber eye band
        box.draw(shader, pos + Vec3(0.0f, 0.7f, 0.0f), Vec3(1.18f, 0.28f, 1.18f), Vec3(0.95f, 0.58f, 0.10f));

        // --- Line-of-Sight / Proximity Floor Indicator ---
        float floorY = 0.03f;
        float outer = standDetectRadius * 2.0f;
        float inner = crouchDetectRadius * 2.0f;
        Vec3 outerColor(0.95f, 0.58f, 0.10f); // Amber standing zone
        Vec3 innerColor(0.95f, 0.22f, 0.12f); // Red crouch danger zone

        // Outer radius cross + thin border lines (standing detection)
        float t = 0.08f;
        box.draw(shader, Vec3(pos.x, floorY, pos.z + standDetectRadius), Vec3(outer, 0.04f, t), outerColor);
        box.draw(shader, Vec3(pos.x, floorY, pos.z - standDetectRadius), Vec3(outer, 0.04f, t), outerColor);
        box.draw(shader, Vec3(pos.x + standDetectRadius, floorY, pos.z), Vec3(t, 0.04f, outer), outerColor);
        box.draw(shader, Vec3(pos.x - standDetectRadius, floorY, pos.z), Vec3(t, 0.04f, outer), outerColor);

        // Inner radius cross (crouch detection)
        box.draw(shader, Vec3(pos.x, floorY + 0.01f, pos.z + crouchDetectRadius), Vec3(inner, 0.04f, t), innerColor);
        box.draw(shader, Vec3(pos.x, floorY + 0.01f, pos.z - crouchDetectRadius), Vec3(inner, 0.04f, t), innerColor);
        box.draw(shader, Vec3(pos.x + crouchDetectRadius, floorY + 0.01f, pos.z), Vec3(t, 0.04f, inner), innerColor);
        box.draw(shader, Vec3(pos.x - crouchDetectRadius, floorY + 0.01f, pos.z), Vec3(t, 0.04f, inner), innerColor);
    }
};

// ---------------------------------------------------------------------------
// 3. THE STALKER (Roaming Patrol)
// Tracks facingDir and draws a visible gaze beam/cone on the floor ahead of it.
// ---------------------------------------------------------------------------
struct Stalker {
    enum State { PATROL, CHASE };
    State state = PATROL;

    std::vector<Vec3> waypoints;
    int currentWP = 0;
    Vec3 pos{ -4.5f, 1.1f, -16.5f };
    Vec3 facingDir{ 1.0f, 0.0f, 0.0f }; // Normalized horizontal direction it is looking
    Vec3 size{ 0.9f, 2.2f, 0.9f };
    float patrolSpeed = 2.6f;
    float chaseSpeed = 5.8f;
    float detectRange = 6.5f;
    float loseRange = 11.0f;

    void reset() {
        state = PATROL;
        currentWP = 0;
        if (!waypoints.empty()) pos = waypoints[0];
        facingDir = { 1.0f, 0.0f, 0.0f };
    }

    bool update(float dt, const Vec3& playerPos, bool playerCrouching, bool playerHiding) {
        Vec3 flatPlayer(playerPos.x, pos.y, playerPos.z);
        float distToPlayer = Vec3::length(flatPlayer - pos);
        float effectiveDetect = playerCrouching ? (detectRange * 0.55f) : detectRange;

        if (state == PATROL) {
            if (!playerHiding && distToPlayer < effectiveDetect && std::fabs(playerPos.y) < 1.5f) {
                state = CHASE;
                std::cout << "[STALKER] Spotted you! Run or hide in a locker (E)!\n";
            }
        }
        else if (state == CHASE) {
            if (playerHiding || distToPlayer > loseRange || std::fabs(playerPos.y) > 2.2f) {
                state = PATROL;
                std::cout << "[STALKER] Lost sight of you.\n";
            }
        }

        Vec3 target = (state == CHASE) ? flatPlayer : waypoints[currentWP];
        Vec3 toTarget = target - pos;
        float dist = Vec3::length(toTarget);

        if (dist > 0.05f) {
            Vec3 dir = Vec3::normalize(toTarget);
            facingDir = Vec3::normalize({ dir.x, 0.0f, dir.z });
            float speed = (state == CHASE) ? chaseSpeed : patrolSpeed;
            pos += dir * (speed * dt);
        }
        else if (state == PATROL && !waypoints.empty()) {
            currentWP = (currentWP + 1) % static_cast<int>(waypoints.size());
        }

        if (!playerHiding && distToPlayer < 0.85f && std::fabs(playerPos.y) < 1.5f) {
            return true;
        }
        return false;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        Vec3 bodyColor = (state == CHASE) ? Vec3(0.95f, 0.25f, 0.12f) : Vec3(0.55f, 0.20f, 0.65f);
        box.draw(shader, pos, size, bodyColor);

        // Directional eye visor placed on the front face of the Stalker
        Vec3 visorPos = pos + Vec3(0.0f, 0.65f, 0.0f) + facingDir * (size.x * 0.48f);
        box.draw(shader, visorPos, Vec3(0.52f, 0.18f, 0.52f), Vec3(0.95f, 0.92f, 0.85f));

        // --- Visible Gaze Cone / Line-of-Sight on the floor ---
        Vec3 coneColor = (state == CHASE) ? Vec3(0.95f, 0.22f, 0.12f) : Vec3(0.75f, 0.40f, 0.90f);
        float floorY = 0.04f;
        const int segments = 4;
        for (int i = 1; i <= segments; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(segments);
            float distAhead = t * detectRange;
            float spreadWidth = 0.35f + t * 1.4f; // Widens like a cone as it extends forward
            Vec3 segPos(
                pos.x + facingDir.x * distAhead,
                floorY,
                pos.z + facingDir.z * distAhead
            );
            box.draw(shader, segPos, Vec3(spreadWidth, 0.03f, spreadWidth), coneColor);
        }
    }
};