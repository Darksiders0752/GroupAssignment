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

// --- LEVEL 3: Collapsed Catwalks (3x Extended Parkour Escape: z = +4 to -468) ---
inline std::vector<LevelBox> buildLevel3() {
    std::vector<LevelBox> boxes;

    const Vec3 padCol(0.26f, 0.28f, 0.30f);
    const Vec3 beamCol(0.32f, 0.30f, 0.26f);
    const Vec3 wallCol(0.45f, 0.38f, 0.18f);
    const Vec3 barCol(0.65f, 0.22f, 0.18f);
    const Vec3 stepCol(0.28f, 0.30f, 0.34f);
    const Vec3 safeCol(0.16f, 0.45f, 0.28f);
    const Vec3 pillarCol(0.18f, 0.19f, 0.21f);

    // =========================================================================
    // ACT 1: z = +4 to -152 (Original Layout)
    // =========================================================================
    boxes.push_back({ Vec3(0.0f, -0.5f,   4.0f), Vec3(6.0f, 1.0f, 10.0f), padCol,  true });
    boxes.push_back({ Vec3(0.0f, -0.5f, -10.0f), Vec3(2.4f, 1.0f, 14.0f), beamCol, true });
    boxes.push_back({ Vec3(3.4f,  2.5f, -24.0f), Vec3(0.8f, 6.0f, 12.0f), wallCol, true });
    boxes.push_back({ Vec3(0.0f, -0.5f, -36.0f), Vec3(4.5f, 1.0f,  8.0f), padCol,  true });
    boxes.push_back({ Vec3(-3.4f, 2.5f, -49.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // High beam sprint with slide-under overhead barrier
    boxes.push_back({ Vec3(0.0f,  0.0f, -66.0f), Vec3(2.6f, 1.0f, 18.0f), beamCol, true });
    boxes.push_back({ Vec3(0.0f,  2.1f, -66.0f), Vec3(3.2f, 1.4f,  1.2f), barCol,  true });

    // Alternating stepping pads
    boxes.push_back({ Vec3(-1.8f, 0.0f, -82.0f), Vec3(2.8f, 1.0f,  6.0f), stepCol, true });
    boxes.push_back({ Vec3(1.8f, 0.2f, -92.0f), Vec3(2.8f, 1.0f,  6.0f), stepCol, true });

    // Double wall-run chain
    boxes.push_back({ Vec3(3.4f, 2.8f, -106.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(-3.4f, 2.8f, -122.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // Narrow sprint beam -> Act 1 checkpoint platform
    boxes.push_back({ Vec3(0.0f,  0.0f, -138.0f), Vec3(2.2f, 1.0f, 14.0f), beamCol, true });
    boxes.push_back({ Vec3(0.0f,  0.0f, -152.0f), Vec3(6.0f, 1.0f, 14.0f), padCol,  true });

    // =========================================================================
    // ACT 2: z = -152 to -308 (Reversed Wall-Runs & Double Slide Beam)
    // =========================================================================
    boxes.push_back({ Vec3(-3.4f, 2.8f, -168.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(0.0f, 0.0f, -182.0f), Vec3(4.5f, 1.0f,  8.0f), padCol,  true });
    boxes.push_back({ Vec3(3.4f, 2.8f, -196.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // Long beam with double slide-under barriers
    boxes.push_back({ Vec3(0.0f,  0.0f, -216.0f), Vec3(2.6f, 1.0f, 24.0f), beamCol, true });
    boxes.push_back({ Vec3(0.0f,  2.1f, -210.0f), Vec3(3.2f, 1.4f,  1.2f), barCol,  true });
    boxes.push_back({ Vec3(0.0f,  2.1f, -222.0f), Vec3(3.2f, 1.4f,  1.2f), barCol,  true });

    // Triple stepping pad zigzag
    boxes.push_back({ Vec3(2.0f, 0.2f, -236.0f), Vec3(2.6f, 1.0f,  6.0f), stepCol, true });
    boxes.push_back({ Vec3(-2.0f, 0.2f, -246.0f), Vec3(2.6f, 1.0f,  6.0f), stepCol, true });
    boxes.push_back({ Vec3(2.0f, 0.4f, -256.0f), Vec3(2.6f, 1.0f,  6.0f), stepCol, true });

    // Triple wall-run chain
    boxes.push_back({ Vec3(-3.4f, 3.0f, -270.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(3.4f, 3.0f, -284.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(-3.4f, 3.0f, -298.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // Act 2 checkpoint platform
    boxes.push_back({ Vec3(0.0f,  0.0f, -312.0f), Vec3(6.0f, 1.0f, 14.0f), padCol,  true });

    // =========================================================================
    // ACT 3: z = -312 to -468 (Final Gauntlet & Safe Zone)
    // =========================================================================
    boxes.push_back({ Vec3(0.0f,  0.0f, -328.0f), Vec3(2.2f, 1.0f, 16.0f), beamCol, true });
    boxes.push_back({ Vec3(0.0f,  2.1f, -328.0f), Vec3(3.2f, 1.4f,  1.2f), barCol,  true });

    boxes.push_back({ Vec3(3.4f, 2.8f, -346.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(-3.4f, 2.8f, -360.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // Narrow stepping pads
    boxes.push_back({ Vec3(0.0f, 0.2f, -374.0f), Vec3(3.4f, 1.0f,  6.0f), padCol,  true });
    boxes.push_back({ Vec3(-2.0f, 0.2f, -384.0f), Vec3(2.6f, 1.0f,  6.0f), stepCol, true });
    boxes.push_back({ Vec3(2.0f, 0.2f, -394.0f), Vec3(2.6f, 1.0f,  6.0f), stepCol, true });
    boxes.push_back({ Vec3(0.0f, 0.4f, -404.0f), Vec3(3.0f, 1.0f,  6.0f), padCol,  true });

    // Final double wall-run
    boxes.push_back({ Vec3(-3.4f, 3.0f, -420.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });
    boxes.push_back({ Vec3(3.4f, 3.0f, -434.0f), Vec3(0.8f, 6.0f, 14.0f), wallCol, true });

    // Final narrow sprint beam with slide barrier
    boxes.push_back({ Vec3(0.0f,  0.0f, -450.0f), Vec3(2.2f, 1.0f, 16.0f), beamCol, true });
    boxes.push_back({ Vec3(0.0f,  2.1f, -450.0f), Vec3(3.2f, 1.4f,  1.2f), barCol,  true });

    // Safe zone platform
    boxes.push_back({ Vec3(0.0f,  0.0f, -466.0f), Vec3(8.0f, 1.0f, 14.0f), safeCol, true });

    // Side guard pillars all the way to -464
    for (float z = 0.0f; z >= -464.0f; z -= 16.0f) {
        boxes.push_back({ Vec3(-6.5f, 3.0f, z), Vec3(1.2f, 10.0f, 1.2f), pillarCol, true });
        boxes.push_back({ Vec3(6.5f, 3.0f, z), Vec3(1.2f, 10.0f, 1.2f), pillarCol, true });
    }

    return boxes;
}

inline AABB getLevel3SafeZone() {
    AABB a;
    a.min = Vec3(-3.8f, -1.0f, -472.0f);
    a.max = Vec3(3.8f, 4.0f, -462.0f);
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

// --- LEVEL 5: Core Evacuation (Hybrid Stealth + 3x Extended Final Parkour Tunnel) ---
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

    // --- 3x Extended Final Parkour Tunnel (z = -24 to -280) ---
    const Vec3 tFloor(0.28f, 0.24f, 0.24f);
    const Vec3 tWall(0.55f, 0.28f, 0.18f);
    const Vec3 tBar(0.75f, 0.20f, 0.20f);

    // Segment 1
    d.staticLevel.push_back({ Vec3(0.0f, -0.5f, -34.0f), Vec3(3.6f, 1.0f, 20.0f), tFloor, true });
    d.staticLevel.push_back({ Vec3(3.6f,  2.5f, -52.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(-3.6f,  2.5f, -68.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -84.0f), Vec3(3.0f, 1.0f, 16.0f), tFloor, true });
    d.staticLevel.push_back({ Vec3(0.0f,  2.1f, -84.0f), Vec3(3.4f, 1.4f,  1.2f), tBar,   true });

    // Segment 2
    d.staticLevel.push_back({ Vec3(-3.6f,  2.5f, -104.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(3.6f,  2.5f, -120.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -138.0f), Vec3(3.2f, 1.0f, 18.0f), tFloor, true });
    d.staticLevel.push_back({ Vec3(0.0f,  2.1f, -138.0f), Vec3(3.4f, 1.4f,  1.2f), tBar,   true });
    d.staticLevel.push_back({ Vec3(-1.8f,  0.2f, -156.0f), Vec3(2.8f, 1.0f,  6.0f), tFloor, true });
    d.staticLevel.push_back({ Vec3(1.8f,  0.2f, -166.0f), Vec3(2.8f, 1.0f,  6.0f), tFloor, true });

    // Segment 3
    d.staticLevel.push_back({ Vec3(3.6f,  2.5f, -182.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(-3.6f,  2.5f, -198.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -216.0f), Vec3(3.0f, 1.0f, 18.0f), tFloor, true });
    d.staticLevel.push_back({ Vec3(0.0f,  2.1f, -216.0f), Vec3(3.4f, 1.4f,  1.2f), tBar,   true });
    d.staticLevel.push_back({ Vec3(3.6f,  2.5f, -236.0f), Vec3(0.8f, 6.0f, 14.0f), tWall,  true });
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -254.0f), Vec3(2.8f, 1.0f, 16.0f), tFloor, true });

    // Final Escape Platform
    d.staticLevel.push_back({ Vec3(0.0f,  0.0f, -272.0f), Vec3(8.0f, 1.0f, 16.0f), Vec3(0.16f, 0.50f, 0.30f), true });

    d.exitZone.min = Vec3(-3.8f, -1.0f, -279.0f);
    d.exitZone.max = Vec3(3.8f, 4.0f, -268.0f);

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