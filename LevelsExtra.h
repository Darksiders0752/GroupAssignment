#pragma once
#include <vector>
#include <string>
#include <cmath>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"
#include "Section2.h"
#include "Enemies.h"

struct DataLog {
    Vec3 pos;
    std::string title;
    std::string line1;
    std::string line2;
    bool read = false;

    bool isPlayerNear(const Vec3& playerPos, float radius = 2.4f) const {
        float dx = playerPos.x - pos.x;
        float dz = playerPos.z - pos.z;
        float dy = playerPos.y - (pos.y - 0.8f);
        return (dx * dx + dz * dz) < (radius * radius) && std::abs(dy) < 2.2f;
    }

    void draw(BoxRenderer& box, Shader& shader, float time, bool highlighted) const {
        box.draw(shader, Vec3(pos.x, pos.y - 0.6f, pos.z), Vec3(0.45f, 1.2f, 0.45f),
            Vec3(0.16f, 0.18f, 0.22f));
        float pulse = 0.7f + 0.3f * std::sin(time * 4.0f);
        Vec3 screenCol = read
            ? Vec3(0.25f, 0.55f, 0.45f)
            : (highlighted ? Vec3(0.35f, 1.0f, 1.0f) : Vec3(0.18f * pulse, 0.78f * pulse, 0.95f * pulse));
        box.draw(shader, Vec3(pos.x, pos.y + 0.15f, pos.z), Vec3(0.55f, 0.35f, 0.18f), screenCol);
    }
};

// --- LEVEL 3: Collapsed Catwalks (Extended Parkour Escape) ---
inline std::vector<LevelBox> buildLevel3() {
    std::vector<LevelBox> boxes;

    // Starting platform
    boxes.push_back({ Vec3(0.0f, -0.5f, 4.0f), Vec3(6.0f, 1.0f, 10.0f), Vec3(0.26f, 0.28f, 0.30f), true });

    // Narrow catwalk beam 1
    boxes.push_back({ Vec3(0.0f, -0.5f, -10.0f), Vec3(2.4f, 1.0f, 14.0f), Vec3(0.32f, 0.30f, 0.26f), true });

    // Wall-run right wall 1
    boxes.push_back({ Vec3(3.4f, 2.5f, -24.0f), Vec3(0.8f, 6.0f, 12.0f), Vec3(0.45f, 0.38f, 0.18f), true });

    // Mid landing pad 1
    boxes.push_back({ Vec3(0.0f, -0.5f, -36.0f), Vec3(4.5f, 1.0f, 8.0f), Vec3(0.26f, 0.28f, 0.30f), true });

    // Wall-run left wall 2
    boxes.push_back({ Vec3(-3.4f, 2.5f, -49.0f), Vec3(0.8f, 6.0f, 14.0f), Vec3(0.45f, 0.38f, 0.18f), true });

    // High beam sprint with slide-under overhead barrier
    boxes.push_back({ Vec3(0.0f, 0.0f, -66.0f), Vec3(2.6f, 1.0f, 18.0f), Vec3(0.32f, 0.30f, 0.26f), true });
    boxes.push_back({ Vec3(0.0f, 2.1f, -66.0f), Vec3(3.2f, 1.4f, 1.2f),  Vec3(0.65f, 0.22f, 0.18f), true });

    // Alternating stepping pads
    boxes.push_back({ Vec3(-1.8f, 0.0f, -82.0f), Vec3(2.8f, 1.0f, 6.0f), Vec3(0.28f, 0.30f, 0.34f), true });
    boxes.push_back({ Vec3(1.8f, 0.2f, -92.0f), Vec3(2.8f, 1.0f, 6.0f), Vec3(0.28f, 0.30f, 0.34f), true });

    // Final double wall-run chain
    boxes.push_back({ Vec3(3.4f, 2.8f, -106.0f), Vec3(0.8f, 6.0f, 14.0f), Vec3(0.45f, 0.38f, 0.18f), true });
    boxes.push_back({ Vec3(-3.4f, 2.8f, -122.0f), Vec3(0.8f, 6.0f, 14.0f), Vec3(0.45f, 0.38f, 0.18f), true });

    // Narrow final sprint beam
    boxes.push_back({ Vec3(0.0f, 0.0f, -138.0f), Vec3(2.2f, 1.0f, 14.0f), Vec3(0.32f, 0.30f, 0.26f), true });

    // Safe zone platform
    boxes.push_back({ Vec3(0.0f, 0.0f, -152.0f), Vec3(8.0f, 1.0f, 14.0f), Vec3(0.16f, 0.45f, 0.28f), true });

    // Side guard pillars
    for (float z = 0.0f; z >= -144.0f; z -= 16.0f) {
        boxes.push_back({ Vec3(-6.5f, 3.0f, z), Vec3(1.2f, 10.0f, 1.2f), Vec3(0.18f, 0.19f, 0.21f), true });
        boxes.push_back({ Vec3(6.5f, 3.0f, z), Vec3(1.2f, 10.0f, 1.2f), Vec3(0.18f, 0.19f, 0.21f), true });
    }

    return boxes;
}

inline AABB getLevel3SafeZone() {
    AABB a;
    a.min = Vec3(-3.8f, -1.0f, -158.0f);
    a.max = Vec3(3.8f, 4.0f, -148.0f);
    return a;
}

// --- LEVEL 4: Observation Decks (Multi-Sentinel Exploration) ---
inline Section2Data buildLevel4() {
    Section2Data d;
    d.toxicFloorY = -5.0f;

    d.staticLevel.push_back({ Vec3(0.0f, -0.5f, -14.0f), Vec3(28.0f, 1.0f, 40.0f), Vec3(0.20f, 0.22f, 0.25f), true });
    d.staticLevel.push_back({ Vec3(-14.5f, 3.0f, -14.0f), Vec3(1.0f, 7.0f, 40.0f), Vec3(0.15f, 0.17f, 0.20f), true });
    d.staticLevel.push_back({ Vec3(14.5f, 3.0f, -14.0f), Vec3(1.0f, 7.0f, 40.0f), Vec3(0.15f, 0.17f, 0.20f), true });
    d.staticLevel.push_back({ Vec3(0.0f, 3.0f,   6.5f), Vec3(29.0f, 7.0f, 1.0f), Vec3(0.15f, 0.17f, 0.20f), true });

    d.staticLevel.push_back({ Vec3(-8.0f, 3.0f, -34.5f), Vec3(13.0f, 7.0f, 1.0f), Vec3(0.15f, 0.17f, 0.20f), true });
    d.staticLevel.push_back({ Vec3(8.0f, 3.0f, -34.5f), Vec3(13.0f, 7.0f, 1.0f), Vec3(0.15f, 0.17f, 0.20f), true });

    d.exitDoorIndex = static_cast<int>(d.staticLevel.size());
    d.staticLevel.push_back({ Vec3(0.0f, 2.2f, -34.5f), Vec3(3.2f, 4.4f, 0.6f), Vec3(0.75f, 0.18f, 0.18f), true });

    d.exitZone.min = Vec3(-2.0f, 0.0f, -36.5f);
    d.exitZone.max = Vec3(2.0f, 4.0f, -34.0f);

    d.staticLevel.push_back({ Vec3(-5.0f, 1.5f, -10.0f), Vec3(2.2f, 3.0f, 2.2f), Vec3(0.28f, 0.30f, 0.34f), true });
    d.staticLevel.push_back({ Vec3(5.0f, 1.5f, -10.0f), Vec3(2.2f, 3.0f, 2.2f), Vec3(0.28f, 0.30f, 0.34f), true });
    d.staticLevel.push_back({ Vec3(0.0f, 1.5f, -18.0f), Vec3(4.0f, 3.0f, 1.6f), Vec3(0.28f, 0.30f, 0.34f), true });
    d.staticLevel.push_back({ Vec3(-6.0f, 1.5f, -26.0f), Vec3(2.4f, 3.0f, 2.4f), Vec3(0.28f, 0.30f, 0.34f), true });
    d.staticLevel.push_back({ Vec3(6.0f, 1.5f, -26.0f), Vec3(2.4f, 3.0f, 2.4f), Vec3(0.28f, 0.30f, 0.34f), true });

    // Lockers (pos, size, exitOffset)
    d.lockers.push_back({ Vec3(-12.0f, 1.15f,  -8.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(1.2f, 0.0f, 0.0f) });
    d.lockers.push_back({ Vec3(12.0f, 1.15f, -16.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(-1.2f, 0.0f, 0.0f) });
    d.lockers.push_back({ Vec3(-12.0f, 1.15f, -24.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(1.2f, 0.0f, 0.0f) });

    d.keys.push_back({ Vec3(-10.0f, 1.2f,  -4.0f), false });
    d.keys.push_back({ Vec3(10.0f, 1.2f,  -4.0f), false });
    d.keys.push_back({ Vec3(-10.0f, 1.2f, -29.0f), false });
    d.keys.push_back({ Vec3(10.0f, 1.2f, -29.0f), false });

    return d;
}

// --- LEVEL 5: Core Evacuation (Hybrid Stealth + Extended Parkour Sprint) ---
inline Section2Data buildLevel5() {
    Section2Data d;
    d.toxicFloorY = -5.0f;

    d.staticLevel.push_back({ Vec3(0.0f, -0.5f, -8.0f), Vec3(20.0f, 1.0f, 26.0f), Vec3(0.22f, 0.18f, 0.18f), true });
    d.staticLevel.push_back({ Vec3(-10.5f, 3.0f, -8.0f), Vec3(1.0f, 7.0f, 26.0f), Vec3(0.16f, 0.14f, 0.15f), true });
    d.staticLevel.push_back({ Vec3(10.5f, 3.0f, -8.0f), Vec3(1.0f, 7.0f, 26.0f), Vec3(0.16f, 0.14f, 0.15f), true });
    d.staticLevel.push_back({ Vec3(0.0f, 3.0f,  5.5f), Vec3(21.0f, 7.0f, 1.0f), Vec3(0.16f, 0.14f, 0.15f), true });

    d.staticLevel.push_back({ Vec3(-6.2f, 3.0f, -21.5f), Vec3(9.0f, 7.0f, 1.0f), Vec3(0.16f, 0.14f, 0.15f), true });
    d.staticLevel.push_back({ Vec3(6.2f, 3.0f, -21.5f), Vec3(9.0f, 7.0f, 1.0f), Vec3(0.16f, 0.14f, 0.15f), true });
    d.exitDoorIndex = static_cast<int>(d.staticLevel.size());
    d.staticLevel.push_back({ Vec3(0.0f, 2.2f, -21.5f), Vec3(3.4f, 4.4f, 0.6f), Vec3(0.85f, 0.16f, 0.16f), true });

    // Extended final parkour tunnel
    d.staticLevel.push_back({ Vec3(0.0f, -0.5f, -34.0f), Vec3(3.6f, 1.0f, 20.0f), Vec3(0.28f, 0.24f, 0.24f), true });
    d.staticLevel.push_back({ Vec3(3.6f,  2.5f, -52.0f), Vec3(0.8f, 6.0f, 14.0f), Vec3(0.55f, 0.28f, 0.18f), true });
    d.staticLevel.push_back({ Vec3(-3.6f,  2.5f, -68.0f), Vec3(0.8f, 6.0f, 14.0f), Vec3(0.55f, 0.28f, 0.18f), true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -84.0f), Vec3(3.0f, 1.0f, 16.0f), Vec3(0.28f, 0.24f, 0.24f), true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -100.0f), Vec3(8.0f, 1.0f, 16.0f), Vec3(0.16f, 0.50f, 0.30f), true });

    d.exitZone.min = Vec3(-3.8f, -1.0f, -107.0f);
    d.exitZone.max = Vec3(3.8f, 4.0f, -96.0f);

    d.staticLevel.push_back({ Vec3(0.0f, 1.4f, -10.0f), Vec3(3.0f, 2.8f, 1.8f), Vec3(0.30f, 0.25f, 0.25f), true });

    // Lockers (pos, size, exitOffset)
    d.lockers.push_back({ Vec3(-8.2f, 1.15f, -10.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(1.2f, 0.0f, 0.0f) });
    d.lockers.push_back({ Vec3(8.2f, 1.15f, -10.0f), Vec3(1.1f, 2.3f, 0.9f), Vec3(-1.2f, 0.0f, 0.0f) });

    d.keys.push_back({ Vec3(-7.0f, 1.2f, -17.0f), false });
    d.keys.push_back({ Vec3(7.0f, 1.2f, -17.0f), false });

    return d;
}

// --- Interactable Data Logs for Levels 2, 4, and 5 ---
inline std::vector<DataLog> buildDataLogsForLevel(int level) {
    std::vector<DataLog> logs;
    if (level == 2) {
        logs.push_back({
            Vec3(-3.5f, 1.0f, -4.0f),
            "LOG 002 // AUXILIARY BAY",
            "POWER REROUTED TO CONTAINMENT.",
            "COLLECT 3 CORES TO UNLOCK EXIT."
            });
    }
    else if (level == 4) {
        logs.push_back({
            Vec3(0.0f, 1.0f, -4.5f),
            "LOG 004 // OBSERVATION DECK",
            "SENTINELS SCAN STANDING TARGETS.",
            "HOLD CTRL TO CROUCH PAST LANES."
            });
    }
    else if (level == 5) {
        logs.push_back({
            Vec3(0.0f, 1.0f, -2.5f),
            "LOG 005 // FINAL PROTOCOL",
            "OVERRIDE LOCK. DO NOT LOOK BACK.",
            "THE WALL FOLLOWS ONCE YOU EXIT."
            });
    }
    return logs;
}