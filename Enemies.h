#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "Math3D.h"
#include "Shader.h"
#include "BoxRenderer.h"

struct Rusher {
    Vec3 pos = Vec3(0.0f, 1.3f, -40.0f);
    float speed = 28.0f;
    float warningTimer = 0.0f;
    float cooldownTimer = 6.0f;
    bool active = false;
    bool warning = false;
    float animTime = 0.0f;

    void reset() {
        pos = Vec3(0.0f, 1.3f, -40.0f);
        warningTimer = 0.0f;
        cooldownTimer = 6.0f;
        active = false;
        warning = false;
        animTime = 0.0f;
    }

    bool isWarning() const { return warning; }

    bool update(float dt, const Vec3& playerPos, bool playerHiding) {
        animTime += dt;

        if (!active && !warning) {
            cooldownTimer -= dt;
            if (cooldownTimer <= 0.0f) {
                warning = true;
                warningTimer = 2.2f;
                pos = Vec3(0.0f, 1.3f, -38.0f);
            }
            return false;
        }

        if (warning) {
            warningTimer -= dt;
            if (warningTimer <= 0.0f) {
                warning = false;
                active = true;
            }
            return false;
        }

        if (active) {
            pos.z += speed * dt;
            if (pos.z > 8.0f) {
                active = false;
                cooldownTimer = 9.0f;
                return false;
            }

            if (!playerHiding) {
                float dx = std::abs(playerPos.x - pos.x);
                float dz = std::abs(playerPos.z - pos.z);
                float dy = std::abs(playerPos.y - (pos.y - 1.3f));
                if (dx < 2.2f && dz < 1.8f && dy < 2.2f) {
                    return true;
                }
            }
        }
        return false;
    }

    void draw(BoxRenderer& box, Shader& shader) const {
        if (!active && !warning) return;

        float pulse = 0.5f + 0.5f * std::sin(animTime * 24.0f);
        Vec3 coreColor = warning
            ? Vec3(1.0f, 0.25f + 0.55f * pulse, 0.15f)
            : Vec3(1.0f, 0.10f, 0.18f);

        // Main armored ram chassis
        box.draw(shader, pos, Vec3(2.4f, 1.5f, 1.8f), Vec3(0.11f, 0.09f, 0.11f));
        // Upper armor shroud
        box.draw(shader, pos + Vec3(0.0f, 0.85f, -0.15f), Vec3(1.9f, 0.35f, 1.5f), Vec3(0.18f, 0.12f, 0.14f));
        // Heavy front hazard bumper
        box.draw(shader, pos + Vec3(0.0f, -0.45f, 0.95f), Vec3(2.65f, 0.45f, 0.32f), Vec3(0.85f, 0.18f, 0.14f));

        // Twin side thruster pods
        box.draw(shader, pos + Vec3(-1.45f, 0.0f, -0.2f), Vec3(0.55f, 0.95f, 1.35f), Vec3(0.15f, 0.15f, 0.17f));
        box.draw(shader, pos + Vec3(1.45f, 0.0f, -0.2f), Vec3(0.55f, 0.95f, 1.35f), Vec3(0.15f, 0.15f, 0.17f));
        // Glowing thruster vents
        box.draw(shader, pos + Vec3(-1.45f, 0.0f, -0.92f), Vec3(0.32f, 0.55f, 0.14f), coreColor);
        box.draw(shader, pos + Vec3(1.45f, 0.0f, -0.92f), Vec3(0.32f, 0.55f, 0.14f), coreColor);

        // Pulsing front eye core
        box.draw(shader, pos + Vec3(0.0f, 0.18f, 0.96f), Vec3(1.45f, 0.36f, 0.18f), coreColor);
        box.draw(shader, pos + Vec3(0.0f, 0.18f, 1.05f), Vec3(0.55f, 0.18f, 0.12f), Vec3(1.0f, 0.92f, 0.85f));
    }
};

struct Sentinel {
    Vec3 pos = Vec3(-8.5f, 1.3f, -20.0f);
    float detectRadius = 5.2f;
    float timeAcc = 0.0f;
    bool alert = false;

    bool checkPlayerCaught(const Vec3& playerPos, bool playerCrouching, bool playerHiding) {
        if (playerHiding) {
            alert = false;
            return false;
        }
        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dist = std::sqrt(dx * dx + dz * dz);

        if (dist < detectRadius && !playerCrouching) {
            alert = true;
            return true;
        }
        alert = (dist < detectRadius * 1.25f && !playerCrouching);
        return false;
    }

    void draw(BoxRenderer& box, Shader& shader) {
        timeAcc += 0.016f;
        float pulse = 0.5f + 0.5f * std::sin(timeAcc * 6.0f);
        Vec3 eyeColor = alert
            ? Vec3(1.0f, 0.12f, 0.15f)
            : Vec3(0.95f, 0.65f + 0.25f * pulse, 0.12f);

        // Heavy armored base pedestal
        box.draw(shader, Vec3(pos.x, 0.25f, pos.z), Vec3(1.5f, 0.5f, 1.5f), Vec3(0.14f, 0.15f, 0.17f));
        // Central pylon column
        box.draw(shader, Vec3(pos.x, 1.15f, pos.z), Vec3(0.75f, 1.4f, 0.75f), Vec3(0.22f, 0.23f, 0.26f));
        // Armored collar rings
        box.draw(shader, Vec3(pos.x, 1.65f, pos.z), Vec3(1.05f, 0.22f, 1.05f), Vec3(0.12f, 0.13f, 0.15f));
        // Optic turret head
        box.draw(shader, Vec3(pos.x, 2.15f, pos.z), Vec3(0.95f, 0.58f, 0.95f), Vec3(0.16f, 0.17f, 0.20f));
        // Glowing wrap-around optic eye bands
        box.draw(shader, Vec3(pos.x, 2.15f, pos.z), Vec3(1.02f, 0.18f, 0.65f), eyeColor);
        box.draw(shader, Vec3(pos.x, 2.15f, pos.z), Vec3(0.65f, 0.18f, 1.02f), eyeColor);

        // Segmented floor scan-zone markers
        Vec3 ringColor = alert ? Vec3(0.95f, 0.15f, 0.18f) : Vec3(0.85f, 0.60f, 0.14f);
        float r = detectRadius;
        for (int i = 0; i < 12; ++i) {
            float angle = (static_cast<float>(i) / 12.0f) * 6.28318f + timeAcc * 0.4f;
            float rx = pos.x + std::cos(angle) * r;
            float rz = pos.z + std::sin(angle) * r;
            box.draw(shader, Vec3(rx, 0.04f, rz), Vec3(0.45f, 0.05f, 0.45f), ringColor);
        }
    }
};

struct Stalker {
    std::vector<Vec3> waypoints;
    int currentWaypoint = 0;
    Vec3 pos = Vec3(-4.5f, 1.1f, -16.5f);
    Vec3 forward = Vec3(1.0f, 0.0f, 0.0f);
    float speed = 3.2f;
    float detectDist = 6.5f;
    float animTime = 0.0f;
    bool alert = false;

    void reset() {
        currentWaypoint = 0;
        if (!waypoints.empty()) {
            pos = waypoints[0];
        }
        forward = Vec3(1.0f, 0.0f, 0.0f);
        animTime = 0.0f;
        alert = false;
    }

    bool update(float dt, const Vec3& playerPos, bool playerCrouching, bool playerHiding) {
        animTime += dt;

        if (!waypoints.empty()) {
            Vec3 target = waypoints[currentWaypoint];
            Vec3 toTarget = target - pos;
            toTarget.y = 0.0f;
            float dist = Vec3::length(toTarget);
            if (dist < 0.25f) {
                currentWaypoint = (currentWaypoint + 1) % static_cast<int>(waypoints.size());
            }
            else {
                forward = Vec3::normalize(toTarget);
                pos = pos + forward * (speed * dt);
            }
        }

        if (playerHiding) {
            alert = false;
            return false;
        }

        Vec3 toPlayer = playerPos - pos;
        toPlayer.y = 0.0f;
        float pDist = Vec3::length(toPlayer);
        float effRange = playerCrouching ? (detectDist * 0.55f) : detectDist;

        if (pDist < effRange && pDist > 0.01f) {
            Vec3 dir = Vec3::normalize(toPlayer);
            float dot = Vec3::dot(forward, dir);
            if (dot > 0.65f) {
                alert = true;
                return true;
            }
        }

        alert = (pDist < effRange * 1.15f);
        return false;
    }

    void draw(BoxRenderer& box, Shader& shader) const {
        float stride = std::sin(animTime * 7.5f) * 0.28f;
        Vec3 right = Vec3::normalize(Vec3::cross(forward, Vec3(0.0f, 1.0f, 0.0f)));
        Vec3 eyeColor = alert ? Vec3(1.0f, 0.12f, 0.18f) : Vec3(0.18f, 0.88f, 0.98f);

        // Articulated hunter legs
        box.draw(shader, Vec3(pos.x, 0.50f, pos.z) - right * 0.26f + forward * stride, Vec3(0.28f, 1.0f, 0.30f), Vec3(0.13f, 0.14f, 0.16f));
        box.draw(shader, Vec3(pos.x, 0.50f, pos.z) + right * 0.26f - forward * stride, Vec3(0.28f, 1.0f, 0.30f), Vec3(0.13f, 0.14f, 0.16f));

        // Armored torso core
        box.draw(shader, Vec3(pos.x, 1.35f, pos.z), Vec3(0.95f, 0.88f, 0.72f), Vec3(0.18f, 0.19f, 0.22f));
        // Heavy shoulder fins
        box.draw(shader, Vec3(pos.x, 1.62f, pos.z) - right * 0.58f, Vec3(0.30f, 0.52f, 0.55f), Vec3(0.12f, 0.13f, 0.15f));
        box.draw(shader, Vec3(pos.x, 1.62f, pos.z) + right * 0.58f, Vec3(0.30f, 0.52f, 0.55f), Vec3(0.12f, 0.13f, 0.15f));

        // Head & glowing visor eye
        Vec3 headPos = Vec3(pos.x, 2.02f, pos.z) + forward * 0.08f;
        box.draw(shader, headPos, Vec3(0.56f, 0.44f, 0.56f), Vec3(0.14f, 0.15f, 0.18f));
        box.draw(shader, headPos + forward * 0.28f, Vec3(0.46f, 0.16f, 0.12f), eyeColor);

        // Floor gaze-cone indicator strips
        Vec3 coneColor = alert ? Vec3(0.98f, 0.16f, 0.20f) : Vec3(0.16f, 0.76f, 0.88f);
        for (int s = 1; s <= 4; ++s) {
            float d = static_cast<float>(s) * 1.4f;
            float spread = 0.22f * static_cast<float>(s);
            Vec3 center = Vec3(pos.x, 0.05f, pos.z) + forward * d;
            box.draw(shader, center - right * spread, Vec3(0.26f, 0.05f, 0.26f), coneColor);
            box.draw(shader, center + right * spread, Vec3(0.26f, 0.05f, 0.26f), coneColor);
        }
    }
};