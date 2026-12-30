#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"

struct Rusher {
    Vec3 pos{ 0.0f, 1.5f, -60.0f };
    float timer = 0.0f;
    float interval = 22.0f;
    float warningTime = 3.5f;
    float speed = 34.0f;
    bool active = false;

    void reset() {
        timer = 0.0f;
        active = false;
        pos = Vec3(0.0f, 1.5f, -60.0f);
    }

    bool isWarning() const {
        return !active && timer >= (interval - warningTime);
    }

    bool update(float dt, const Vec3& playerPos, bool playerHiding) {
        timer += dt;
        if (!active && timer >= interval) {
            active = true;
            pos = Vec3(0.0f, 1.5f, -52.0f);
        }

        if (active) {
            pos.z += speed * dt;
            if (!playerHiding) {
                float dx = std::fabs(playerPos.x - pos.x);
                float dz = std::fabs(playerPos.z - pos.z);
                if (dx < 2.2f && dz < 2.0f) {
                    return true;
                }
            }
            if (pos.z > 14.0f) {
                active = false;
                timer = 0.0f;
            }
        }
        return false;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        if (!active) return;

        const Vec3 armorDark(0.14f, 0.05f, 0.07f);
        const Vec3 armorRed(0.72f, 0.08f, 0.14f);
        const Vec3 glowCore(1.00f, 0.22f, 0.28f);
        const Vec3 eyeWhite(1.00f, 0.92f, 0.92f);

        // Main armored hull
        box.draw(shader, pos, Vec3(3.0f, 2.2f, 2.6f), armorDark);
        box.draw(shader, pos + Vec3(0.0f, 0.15f, 0.05f), Vec3(3.3f, 1.5f, 2.0f), armorRed);

        // Heavy front ramming plow / bumper
        box.draw(shader, pos + Vec3(0.0f, -0.75f, 1.38f), Vec3(3.5f, 0.75f, 0.45f), armorDark);
        box.draw(shader, pos + Vec3(-1.35f, -0.35f, 1.48f), Vec3(0.35f, 1.25f, 0.35f), armorRed);
        box.draw(shader, pos + Vec3(1.35f, -0.35f, 1.48f), Vec3(0.35f, 1.25f, 0.35f), armorRed);

        // Recessed glowing maw & twin eye slits
        box.draw(shader, pos + Vec3(0.0f, 0.42f, 1.32f), Vec3(2.3f, 0.48f, 0.16f), glowCore);
        box.draw(shader, pos + Vec3(-0.72f, 0.44f, 1.40f), Vec3(0.62f, 0.22f, 0.10f), eyeWhite);
        box.draw(shader, pos + Vec3(0.72f, 0.44f, 1.40f), Vec3(0.62f, 0.22f, 0.10f), eyeWhite);
        for (float tx = -0.75f; tx <= 0.75f; tx += 0.50f) {
            box.draw(shader, pos + Vec3(tx, -0.35f, 1.36f), Vec3(0.14f, 0.55f, 0.16f), eyeWhite);
        }

        // Side thruster pods
        box.draw(shader, pos + Vec3(-1.85f, 0.0f, -0.35f), Vec3(0.55f, 1.15f, 1.9f), armorDark);
        box.draw(shader, pos + Vec3(1.85f, 0.0f, -0.35f), Vec3(0.55f, 1.15f, 1.9f), armorDark);
        box.draw(shader, pos + Vec3(-1.85f, 0.0f, -1.32f), Vec3(0.40f, 0.85f, 0.18f), glowCore);
        box.draw(shader, pos + Vec3(1.85f, 0.0f, -1.32f), Vec3(0.40f, 0.85f, 0.18f), glowCore);

        // Dorsal spines
        for (float sz = -0.8f; sz <= 0.8f; sz += 0.8f) {
            box.draw(shader, pos + Vec3(0.0f, 1.32f, sz), Vec3(0.42f, 0.55f, 0.35f), glowCore);
            box.draw(shader, pos + Vec3(-0.95f, 1.18f, sz), Vec3(0.28f, 0.38f, 0.28f), armorRed);
            box.draw(shader, pos + Vec3(0.95f, 1.18f, sz), Vec3(0.28f, 0.38f, 0.28f), armorRed);
        }
    }
};

struct Sentinel {
    Vec3 pos{ -8.5f, 1.3f, -20.0f };
    float catchRange = 3.2f;

    bool checkPlayerCaught(const Vec3& playerPos, bool playerCrouching, bool playerHiding) const {
        if (playerHiding || playerCrouching) return false;
        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dy = std::fabs(playerPos.y - (pos.y - 1.0f));
        return (dx * dx + dz * dz) < (catchRange * catchRange) && dy < 2.2f;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        const Vec3 baseMetal(0.11f, 0.12f, 0.15f);
        const Vec3 shellDark(0.18f, 0.20f, 0.24f);
        const Vec3 trimAmber(0.85f, 0.45f, 0.08f);
        const Vec3 eyeGlow(1.00f, 0.72f, 0.18f);

        // Grounded heavy pedestal base
        box.draw(shader, pos + Vec3(0.0f, -1.18f, 0.0f), Vec3(1.55f, 0.26f, 1.55f), baseMetal);
        box.draw(shader, pos + Vec3(0.0f, -0.95f, 0.0f), Vec3(1.25f, 0.24f, 1.25f), shellDark);

        // Main armored column
        box.draw(shader, pos + Vec3(0.0f, -0.10f, 0.0f), Vec3(0.82f, 1.65f, 0.82f), shellDark);
        for (float rx : { -0.44f, 0.44f }) {
            for (float rz : { -0.44f, 0.44f }) {
                box.draw(shader, pos + Vec3(rx, -0.10f, rz), Vec3(0.18f, 1.55f, 0.18f), baseMetal);
            }
        }

        // Armored sensor head / shroud
        box.draw(shader, pos + Vec3(0.0f, 0.92f, 0.0f), Vec3(1.05f, 0.68f, 1.05f), baseMetal);
        box.draw(shader, pos + Vec3(0.0f, 1.32f, 0.0f), Vec3(0.76f, 0.22f, 0.76f), shellDark);

        // 4-way amber scanner lens slits
        box.draw(shader, pos + Vec3(0.0f, 0.95f, 0.54f), Vec3(0.74f, 0.20f, 0.08f), eyeGlow);
        box.draw(shader, pos + Vec3(0.0f, 0.95f, -0.54f), Vec3(0.74f, 0.20f, 0.08f), eyeGlow);
        box.draw(shader, pos + Vec3(0.54f, 0.95f, 0.0f), Vec3(0.08f, 0.20f, 0.74f), eyeGlow);
        box.draw(shader, pos + Vec3(-0.54f, 0.95f, 0.0f), Vec3(0.08f, 0.20f, 0.74f), eyeGlow);

        // Floating side emitter fins
        box.draw(shader, pos + Vec3(-0.68f, 0.55f, 0.0f), Vec3(0.16f, 0.72f, 0.38f), trimAmber);
        box.draw(shader, pos + Vec3(0.68f, 0.55f, 0.0f), Vec3(0.16f, 0.72f, 0.38f), trimAmber);

        // Top antenna mast & beacon tip
        box.draw(shader, pos + Vec3(0.0f, 1.65f, 0.0f), Vec3(0.10f, 0.55f, 0.10f), baseMetal);
        box.draw(shader, pos + Vec3(0.0f, 1.98f, 0.0f), Vec3(0.22f, 0.22f, 0.22f), eyeGlow);

        // --- Floor Range Circle (catchRange) ---
        const int segments = 32;
        const float ringY = 0.03f;
        const Vec3 ringColor(1.00f, 0.62f, 0.12f);
        for (int i = 0; i < segments; ++i) {
            float angle = (2.0f * 3.14159265f * i) / segments;
            float rx = pos.x + std::cos(angle) * catchRange;
            float rz = pos.z + std::sin(angle) * catchRange;
            box.draw(shader, Vec3(rx, ringY, rz), Vec3(0.32f, 0.04f, 0.32f), ringColor);
        }
    }
};

struct Stalker {
    std::vector<Vec3> waypoints;
    int currentWaypoint = 0;

    Vec3 pos{ -4.5f, 1.1f, -16.5f };
    Vec3 facing{ 1.0f, 0.0f, 0.0f }; // Normalized XZ forward vector

    float patrolSpeed = 3.0f;
    float chaseSpeed = 5.4f;
    float detectRangeStand = 9.5f;
    float detectRangeCrouch = 5.5f;
    float visionCosThreshold = 0.707f; // cos(45 deg) => 90-degree front vision cone
    float catchRadius = 1.25f;

    bool isChasing = false;
    bool isMoving = false;
    float walkPhase = 0.0f;
    float alertTimer = 0.0f;
    float loseSightDuration = 2.0f;

    static float lenXZ(float x, float z) {
        return std::sqrt(x * x + z * z);
    }

    static bool hasFloorUnder(float x, float z, const std::vector<LevelBox>& levelBoxes) {
        for (const auto& b : levelBoxes) {
            if (!b.collidable) continue;
            AABB a = b.getAABB();
            if (a.max.y >= -0.4f && a.max.y <= 0.45f) {
                if (x >= a.min.x + 0.25f && x <= a.max.x - 0.25f &&
                    z >= a.min.z + 0.25f && z <= a.max.z - 0.25f) {
                    return true;
                }
            }
        }
        return false;
    }

    void reset() {
        currentWaypoint = 0;
        if (!waypoints.empty()) {
            pos = waypoints[0];
            if (waypoints.size() > 1) {
                float dx = waypoints[1].x - waypoints[0].x;
                float dz = waypoints[1].z - waypoints[0].z;
                float d = lenXZ(dx, dz);
                if (d > 0.001f) {
                    facing = Vec3(dx / d, 0.0f, dz / d);
                }
            }
        }
        isChasing = false;
        isMoving = false;
        walkPhase = 0.0f;
        alertTimer = 0.0f;
    }

    bool isAlert() const {
        return isChasing;
    }

    bool canSeePlayer(const Vec3& playerPos, bool playerCrouching, bool playerHiding) const {
        if (playerHiding) return false;

        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dist = lenXZ(dx, dz);
        float maxRange = playerCrouching ? detectRangeCrouch : detectRangeStand;

        if (dist > maxRange || dist < 0.001f) return false;

        float dirX = dx / dist;
        float dirZ = dz / dist;
        float dot = facing.x * dirX + facing.z * dirZ;

        // Only triggers if player is in front of Stalker within its vision cone
        return dot >= visionCosThreshold;
    }

    bool update(float dt, const Vec3& playerPos, bool playerCrouching, bool playerHiding,
        const std::vector<LevelBox>* levelBoxes = nullptr) {
        bool seesPlayer = canSeePlayer(playerPos, playerCrouching, playerHiding);

        if (seesPlayer) {
            isChasing = true;
            alertTimer = loseSightDuration;
        }
        else if (isChasing) {
            if (playerHiding) {
                isChasing = false;
                alertTimer = 0.0f;
            }
            else {
                alertTimer -= dt;
                if (alertTimer <= 0.0f) {
                    isChasing = false;
                    alertTimer = 0.0f;
                }
            }
        }

        Vec3 targetPos = pos;
        float moveSpeed = patrolSpeed;

        if (isChasing) {
            targetPos = Vec3(playerPos.x, pos.y, playerPos.z);
            moveSpeed = chaseSpeed;
        }
        else if (!waypoints.empty()) {
            targetPos = waypoints[currentWaypoint];
            float wx = targetPos.x - pos.x;
            float wz = targetPos.z - pos.z;
            if (lenXZ(wx, wz) < 0.4f) {
                currentWaypoint = (currentWaypoint + 1) % static_cast<int>(waypoints.size());
                targetPos = waypoints[currentWaypoint];
            }
        }

        float prevX = pos.x;
        float prevZ = pos.z;

        float tx = targetPos.x - pos.x;
        float tz = targetPos.z - pos.z;
        float distToTarget = lenXZ(tx, tz);
        if (distToTarget > 0.001f) {
            float moveX = tx / distToTarget;
            float moveZ = tz / distToTarget;
            facing = Vec3(moveX, 0.0f, moveZ);

            float nextX = pos.x + moveX * moveSpeed * dt;
            float nextZ = pos.z + moveZ * moveSpeed * dt;

            if (!levelBoxes) {
                pos.x = nextX;
                pos.z = nextZ;
            }
            else {
                if (hasFloorUnder(nextX, nextZ, *levelBoxes)) {
                    pos.x = nextX;
                    pos.z = nextZ;
                }
                else {
                    if (hasFloorUnder(nextX, pos.z, *levelBoxes)) pos.x = nextX;
                    if (hasFloorUnder(pos.x, nextZ, *levelBoxes)) pos.z = nextZ;
                }
            }
        }

        float moved = lenXZ(pos.x - prevX, pos.z - prevZ);
        isMoving = (moved > 0.0005f);
        if (isMoving) {
            walkPhase += dt * (isChasing ? 12.0f : 6.8f);
        }
        else {
            // Smoothly relax walk phase toward neutral stance when stopped
            walkPhase *= std::max(0.0f, 1.0f - dt * 8.0f);
        }

        // Catch check
        if (!playerHiding) {
            float dx = playerPos.x - pos.x;
            float dz = playerPos.z - pos.z;
            float dy = std::fabs(playerPos.y - (pos.y - 0.9f));
            if ((dx * dx + dz * dz) < (catchRadius * catchRadius) && dy < 1.8f) {
                return true;
            }
        }

        return false;
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        const Vec3 bodyCol = isChasing ? Vec3(0.45f, 0.08f, 0.10f) : Vec3(0.16f, 0.20f, 0.25f);
        const Vec3 trimCol = isChasing ? Vec3(0.82f, 0.14f, 0.16f) : Vec3(0.26f, 0.32f, 0.38f);
        const Vec3 jointCol = Vec3(0.08f, 0.09f, 0.11f);
        const Vec3 eyeCol = isChasing ? Vec3(1.00f, 0.16f, 0.16f) : Vec3(0.18f, 0.90f, 0.98f);

        Vec3 fwd(facing.x, 0.0f, facing.z);
        Vec3 right(-fwd.z, 0.0f, fwd.x);

        // Gait animation offsets
        float swing = isMoving ? std::sin(walkPhase) : 0.0f;
        float bobY = isMoving ? std::fabs(std::sin(walkPhase)) * (isChasing ? 0.09f : 0.05f) : 0.0f;
        float legStride = isChasing ? 0.38f : 0.26f;
        float armStride = isChasing ? 0.42f : 0.28f;

        Vec3 basePos = pos + Vec3(0.0f, bobY, 0.0f);

        // Legs & feet (alternating forward/back stride + slight lift)
        for (int i = 0; i < 2; ++i) {
            float side = (i == 0) ? -0.22f : 0.22f;
            float phase = (i == 0) ? swing : -swing;
            float strideF = phase * legStride;
            float liftY = std::max(0.0f, phase) * (isChasing ? 0.14f : 0.08f);

            Vec3 footPos = pos + right * side + Vec3(0.0f, -1.00f + liftY, 0.0f) + fwd * (0.06f + strideF);
            Vec3 shinPos = pos + right * side + Vec3(0.0f, -0.62f + liftY * 0.6f, 0.0f) + fwd * (strideF * 0.65f);
            Vec3 kneePos = pos + right * side + Vec3(0.0f, -0.34f + liftY * 0.3f, 0.0f) + fwd * (0.05f + strideF * 0.35f);
            box.draw(shader, footPos, Vec3(0.24f, 0.16f, 0.38f), jointCol);
            box.draw(shader, shinPos, Vec3(0.20f, 0.62f, 0.22f), bodyCol);
            box.draw(shader, kneePos, Vec3(0.24f, 0.16f, 0.24f), trimCol);
        }

        // Armored waist & torso
        box.draw(shader, basePos + Vec3(0.0f, -0.10f, 0.0f), Vec3(0.58f, 0.36f, 0.38f), jointCol);
        box.draw(shader, basePos + Vec3(0.0f, 0.34f, 0.0f), Vec3(0.76f, 0.68f, 0.48f), bodyCol);

        // Chest core reactor
        box.draw(shader, basePos + Vec3(0.0f, 0.42f, 0.0f) + fwd * 0.25f, Vec3(0.28f, 0.24f, 0.10f), eyeCol);

        // Dorsal backpack & spine glow
        box.draw(shader, basePos + Vec3(0.0f, 0.40f, 0.0f) - fwd * 0.28f, Vec3(0.50f, 0.54f, 0.22f), jointCol);
        box.draw(shader, basePos + Vec3(0.0f, 0.44f, 0.0f) - fwd * 0.40f, Vec3(0.18f, 0.34f, 0.08f), eyeCol);

        // Shoulder pauldrons & arms (swing opposite to legs)
        for (int i = 0; i < 2; ++i) {
            float side = (i == 0) ? -0.50f : 0.50f;
            float phase = (i == 0) ? -swing : swing;
            float armF = phase * armStride;
            float armLift = std::fabs(phase) * 0.04f;

            Vec3 shPos = basePos + right * side + Vec3(0.0f, 0.60f, 0.0f);
            Vec3 armPos = basePos + right * (side * 1.04f) + Vec3(0.0f, 0.14f + armLift, 0.0f) + fwd * (0.12f + armF * 0.65f);
            Vec3 handPos = basePos + right * (side * 1.04f) + Vec3(0.0f, -0.22f + armLift * 1.4f, 0.0f) + fwd * (0.24f + armF);
            box.draw(shader, shPos, Vec3(0.30f, 0.28f, 0.42f), trimCol);
            box.draw(shader, armPos, Vec3(0.20f, 0.66f, 0.22f), bodyCol);
            box.draw(shader, handPos, Vec3(0.18f, 0.22f, 0.26f), jointCol);
        }

        // Hooded head & directional visor
        box.draw(shader, basePos + Vec3(0.0f, 0.90f, 0.0f) + fwd * 0.04f, Vec3(0.46f, 0.42f, 0.46f), trimCol);
        box.draw(shader, basePos + Vec3(0.0f, 1.12f, 0.0f), Vec3(0.34f, 0.12f, 0.38f), jointCol);
        box.draw(shader, basePos + Vec3(0.0f, 0.92f, 0.0f) + fwd * 0.27f, Vec3(0.36f, 0.14f, 0.10f), eyeCol);

        // Side sensor horns
        box.draw(shader, basePos + Vec3(0.0f, 1.04f, 0.0f) + right * 0.24f - fwd * 0.06f, Vec3(0.08f, 0.24f, 0.16f), trimCol);
        box.draw(shader, basePos + Vec3(0.0f, 1.04f, 0.0f) - right * 0.24f - fwd * 0.06f, Vec3(0.08f, 0.24f, 0.16f), trimCol);

        // --- Floor Line-of-Sight Vision Cone (±45 deg, detectRangeStand) ---
        const float baseAngle = std::atan2(fwd.z, fwd.x);
        const float halfCone = 0.785398f; // 45 degrees in radians
        const float coneY = 0.04f;
        const int arcSteps = 12;
        const int raySteps = 8;

        for (float sign : { -1.0f, 1.0f }) {
            float a = baseAngle + sign * halfCone;
            float dx = std::cos(a);
            float dz = std::sin(a);
            for (int r = 1; r <= raySteps; ++r) {
                float d = (detectRangeStand * r) / raySteps;
                box.draw(shader, Vec3(pos.x + dx * d, coneY, pos.z + dz * d),
                    Vec3(0.18f, 0.03f, 0.18f), eyeCol);
            }
        }

        for (int i = 0; i <= arcSteps; ++i) {
            float t = static_cast<float>(i) / arcSteps;
            float a = (baseAngle - halfCone) + t * (2.0f * halfCone);
            float ax = pos.x + std::cos(a) * detectRangeStand;
            float az = pos.z + std::sin(a) * detectRangeStand;
            box.draw(shader, Vec3(ax, coneY, az), Vec3(0.24f, 0.03f, 0.24f), eyeCol);
        }
    }
};