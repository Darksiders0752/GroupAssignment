#pragma once
#include <vector>
#include <cmath>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"

struct Locker {
    Vec3 pos{ 0.0f, 1.15f, 0.0f };
    Vec3 size{ 1.1f, 2.3f, 0.9f };
    Vec3 exitOffset{ 0.0f, 0.0f, 1.2f };

    bool isPlayerNear(const Vec3& playerPos, float maxDist = 2.2f) const {
        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dy = std::fabs(playerPos.y - (pos.y - size.y * 0.5f));
        return (dx * dx + dz * dz) < (maxDist * maxDist) && dy < 1.8f;
    }

    void draw(const BoxRenderer& box, const Shader& shader, bool highlighted) const {
        Vec3 bodyColor = highlighted ? Vec3(0.20f, 0.48f, 0.56f) : Vec3(0.16f, 0.22f, 0.26f);
        Vec3 doorColor = highlighted ? Vec3(0.18f, 0.90f, 0.96f) : Vec3(0.26f, 0.30f, 0.34f);
        Vec3 ventColor(0.08f, 0.10f, 0.12f);

        // Main steel locker shell
        box.draw(shader, pos, size, bodyColor);
        // Front door panel
        box.draw(shader, pos + Vec3(0.0f, 0.0f, size.z * 0.48f), Vec3(size.x * 0.84f, size.y * 0.90f, 0.08f), doorColor);
        // Top louver vents
        box.draw(shader, pos + Vec3(0.0f, 0.65f, size.z * 0.53f), Vec3(size.x * 0.58f, 0.08f, 0.04f), ventColor);
        box.draw(shader, pos + Vec3(0.0f, 0.48f, size.z * 0.53f), Vec3(size.x * 0.58f, 0.08f, 0.04f), ventColor);
    }
};

struct KeyItem {
    Vec3 pos{ 0.0f, 1.0f, 0.0f };
    bool collected = false;

    bool isPlayerNear(const Vec3& playerPos, float maxDist = 1.4f) const {
        if (collected) return false;
        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dy = std::fabs((playerPos.y + 0.9f) - pos.y);
        return (dx * dx + dz * dz) < (maxDist * maxDist) && dy < 1.6f;
    }

    void draw(const BoxRenderer& box, const Shader& shader, float time) const {
        if (collected) return;
        float bob = std::sin(time * 3.5f) * 0.18f;
        Vec3 p = pos + Vec3(0.0f, bob, 0.0f);
        // Glowing Energy Core
        box.draw(shader, p, Vec3(0.42f, 0.42f, 0.42f), Vec3(0.98f, 0.86f, 0.18f));
        box.draw(shader, p, Vec3(0.58f, 0.12f, 0.12f), Vec3(0.18f, 0.92f, 1.00f));
        box.draw(shader, p, Vec3(0.12f, 0.58f, 0.12f), Vec3(0.18f, 0.92f, 1.00f));
    }
};

struct Section2Data {
    std::vector<LevelBox> staticLevel;
    std::vector<Locker> lockers;
    std::vector<KeyItem> keys;

    int movingPlatformIndex = -1;
    int exitDoorIndex = -1;
    float platTime = 0.0f;
    float platBaseY = -0.25f;
    float platAmplitude = 1.8f;
    float platSpeed = 1.15f;

    float toxicFloorY = -5.8f;
    AABB exitZone{ { -2.2f, -0.5f, -47.0f },{ 2.2f, 3.5f, -42.5f } };
    bool exitUnlocked = false;

    int keysCollected() const {
        int count = 0;
        for (const auto& k : keys) {
            if (k.collected) ++count;
        }
        return count;
    }

    AABB getMovingPlatformAABB() const {
        if (movingPlatformIndex < 0) return {};
        return staticLevel[movingPlatformIndex].getAABB();
    }

    float update(float dt) {
        if (movingPlatformIndex < 0) return 0.0f;
        float prevY = staticLevel[movingPlatformIndex].pos.y;
        platTime += dt;
        float newY = platBaseY + std::sin(platTime * platSpeed) * platAmplitude;
        staticLevel[movingPlatformIndex].pos.y = newY;
        return newY - prevY;
    }

    void reset() {
        platTime = 0.0f;
        if (movingPlatformIndex >= 0) {
            staticLevel[movingPlatformIndex].pos.y = platBaseY;
        }
        for (auto& k : keys) k.collected = false;
        exitUnlocked = false;
        if (exitDoorIndex >= 0) {
            staticLevel[exitDoorIndex].collidable = true;
            staticLevel[exitDoorIndex].color = Vec3(0.85f, 0.16f, 0.18f);
        }
    }
};

inline Section2Data buildSection2() {
    Section2Data data;
    auto& lvl = data.staticLevel;

    // Vector 2 Abandoned Industrial Facility Palette
    const Vec3 floorMetal(0.20f, 0.22f, 0.25f);
    const Vec3 concreteWall(0.24f, 0.26f, 0.29f);
    const Vec3 steelBeam(0.11f, 0.12f, 0.14f);
    const Vec3 hazardYellow(0.88f, 0.68f, 0.12f);
    const Vec3 lightStrip(0.82f, 0.94f, 0.98f);
    const Vec3 pipeRust(0.34f, 0.21f, 0.17f);
    const Vec3 toxicSludge(0.08f, 0.56f, 0.34f);
    const Vec3 exitLockedRed(0.85f, 0.16f, 0.18f);

    // --- Massive toxic pit floor far below ---
    lvl.push_back({ Vec3(0.0f, -6.5f, -18.0f), Vec3(46.0f, 1.0f, 76.0f), toxicSludge, false });

    // --- Spawn Entry Platform (z = +8 to -4) ---
    lvl.push_back({ Vec3(0.0f, -0.25f, 2.0f), Vec3(7.0f, 0.5f, 12.0f), floorMetal });
    lvl.push_back({ Vec3(0.0f, 0.01f, -3.75f), Vec3(6.8f, 0.03f, 0.5f), hazardYellow, false });
    // Entry back wall + structural frame
    lvl.push_back({ Vec3(0.0f, 2.2f, 8.2f), Vec3(7.4f, 5.0f, 0.5f), concreteWall });
    lvl.push_back({ Vec3(-3.3f, -2.5f, 2.0f), Vec3(0.6f, 10.0f, 0.6f), steelBeam, false });
    lvl.push_back({ Vec3(3.3f, -2.5f, 2.0f), Vec3(0.6f, 10.0f, 0.6f), steelBeam, false });

    // --- Narrow Approach Bridge (z = -4 to -14) ---
    lvl.push_back({ Vec3(0.0f, -0.25f, -9.0f), Vec3(3.6f, 0.5f, 10.0f), floorMetal });
    lvl.push_back({ Vec3(-1.72f, 0.02f, -9.0f), Vec3(0.18f, 0.06f, 10.0f), hazardYellow, false });
    lvl.push_back({ Vec3(1.72f, 0.02f, -9.0f), Vec3(0.18f, 0.06f, 10.0f), hazardYellow, false });

    // --- Central Industrial Hub (z = -14 to -26, x = -6 to +6) ---
    lvl.push_back({ Vec3(0.0f, -0.25f, -20.0f), Vec3(12.0f, 0.5f, 12.0f), floorMetal });
    // Hazard border strips around Central Hub edges
    lvl.push_back({ Vec3(0.0f, 0.01f, -14.25f), Vec3(11.8f, 0.03f, 0.45f), hazardYellow, false });
    lvl.push_back({ Vec3(0.0f, 0.01f, -25.75f), Vec3(11.8f, 0.03f, 0.45f), hazardYellow, false });

    // Corner support pillars going down into the toxic pit & up to overhead truss
    for (float px : { -5.6f, 5.6f }) {
        for (float pz : { -14.4f, -25.6f }) {
            lvl.push_back({ Vec3(px, -0.5f, pz), Vec3(0.75f, 12.0f, 0.75f), steelBeam });
        }
    }
    // Overhead steel trusses & fluorescent light strips across the hub
    lvl.push_back({ Vec3(0.0f, 5.2f, -14.4f), Vec3(12.0f, 0.45f, 0.55f), steelBeam, false });
    lvl.push_back({ Vec3(0.0f, 5.2f, -25.6f), Vec3(12.0f, 0.45f, 0.55f), steelBeam, false });
    lvl.push_back({ Vec3(-5.6f, 5.2f, -20.0f), Vec3(0.55f, 0.45f, 11.6f), steelBeam, false });
    lvl.push_back({ Vec3(5.6f, 5.2f, -20.0f), Vec3(0.55f, 0.45f, 11.6f), steelBeam, false });
    lvl.push_back({ Vec3(0.0f, 5.15f, -20.0f), Vec3(3.2f, 0.08f, 1.4f), lightStrip, false });

    // --- Left Wing (Sentinel chokepoint + Energy Core #1) ---
    lvl.push_back({ Vec3(-10.5f, -0.25f, -20.0f), Vec3(9.0f, 0.5f, 4.2f), floorMetal });
    lvl.push_back({ Vec3(-10.5f, 0.02f, -18.0f), Vec3(8.8f, 0.06f, 0.2f), hazardYellow, false });
    lvl.push_back({ Vec3(-10.5f, 0.02f, -22.0f), Vec3(8.8f, 0.06f, 0.2f), hazardYellow, false });
    lvl.push_back({ Vec3(-14.6f, 1.2f, -20.0f), Vec3(0.6f, 3.0f, 4.2f), concreteWall });
    lvl.push_back({ Vec3(-14.6f, -3.5f, -20.0f), Vec3(0.7f, 6.0f, 0.7f), steelBeam, false });

    // --- Right Wing (Moving Industrial Platform + Energy Core #2) ---
    lvl.push_back({ Vec3(8.2f, -0.25f, -20.0f), Vec3(4.4f, 0.5f, 4.0f), floorMetal });
    data.movingPlatformIndex = static_cast<int>(lvl.size());
    lvl.push_back({ Vec3(12.8f, data.platBaseY, -20.0f), Vec3(4.2f, 0.45f, 4.0f), hazardYellow });
    lvl.push_back({ Vec3(17.5f, -0.25f, -20.0f), Vec3(4.8f, 0.5f, 4.6f), floorMetal });
    lvl.push_back({ Vec3(17.5f, -3.5f, -20.0f), Vec3(0.8f, 6.0f, 0.8f), steelBeam, false });
    // Industrial rusted pipe running above the right wing
    lvl.push_back({ Vec3(12.8f, 4.2f, -18.2f), Vec3(14.0f, 0.48f, 0.48f), pipeRust, false });

    // --- North Catwalk to Exit Blast Door (z = -26 to -46) ---
    lvl.push_back({ Vec3(0.0f, -0.25f, -36.0f), Vec3(4.8f, 0.5f, 20.0f), floorMetal });
    lvl.push_back({ Vec3(-2.3f, 0.02f, -36.0f), Vec3(0.2f, 0.06f, 20.0f), hazardYellow, false });
    lvl.push_back({ Vec3(2.3f, 0.02f, -36.0f), Vec3(0.2f, 0.06f, 20.0f), hazardYellow, false });
    // Exit containment door frame
    lvl.push_back({ Vec3(-2.5f, 2.0f, -42.2f), Vec3(0.6f, 4.4f, 0.8f), steelBeam });
    lvl.push_back({ Vec3(2.5f, 2.0f, -42.2f), Vec3(0.6f, 4.4f, 0.8f), steelBeam });
    lvl.push_back({ Vec3(0.0f, 4.1f, -42.2f), Vec3(5.6f, 0.6f, 0.8f), steelBeam });
    lvl.push_back({ Vec3(0.0f, 4.35f, -34.0f), Vec3(1.6f, 0.08f, 2.2f), lightStrip, false });

    // Locked Exit Blast Door (turns green & non-collidable when all 3 keys collected)
    data.exitDoorIndex = static_cast<int>(lvl.size());
    lvl.push_back({ Vec3(0.0f, 1.9f, -42.2f), Vec3(4.4f, 3.8f, 0.45f), exitLockedRed, true });

    // --- Hiding Lockers (Press E to hide from Rusher/Stalker) ---
    data.lockers.push_back({ Vec3(-2.8f, 1.15f,  2.5f), Vec3(1.1f, 2.3f, 0.9f), Vec3(1.2f, 0.0f, 0.0f) });
    data.lockers.push_back({ Vec3(4.6f, 1.15f, -15.6f), Vec3(1.1f, 2.3f, 0.9f), Vec3(-1.2f, 0.0f, 0.0f) });
    data.lockers.push_back({ Vec3(-4.6f, 1.15f, -24.4f), Vec3(1.1f, 2.3f, 0.9f), Vec3(1.2f, 0.0f, 0.0f) });
    data.lockers.push_back({ Vec3(1.7f, 1.15f, -34.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(-1.2f, 0.0f, 0.0f) });

    // --- 3 Energy Cores ---
    data.keys.push_back({ Vec3(-13.4f, 1.1f, -20.0f), false }); // Left wing (past Sentinel)
    data.keys.push_back({ Vec3(17.8f, 1.1f, -20.0f), false }); // Right wing (across moving platform)
    data.keys.push_back({ Vec3(0.0f, 1.1f, -38.5f), false }); // North catwalk before exit door

    return data;
}