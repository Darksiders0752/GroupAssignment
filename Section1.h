#pragma once
#include <vector>
#include <iostream>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"
using namespace std;

struct ShadowWall {
    float z = 14.0f;         // Starts behind the player (spawn is z = 4.0)
    float startZ = 14.0f;
    float speed = 5.4f;      // Faster than walking (5.5 barely matches), forces sprinting & sliding!
    float width = 6.5f;
    float height = 5.0f;
    float thickness = 2.0f;
    bool active = true;

    void reset() {
        z = startZ;
        active = true;
    }

    void update(float dt) {
        if (!active) return;
        z -= speed * dt; // Advances toward -Z
    }

    AABB getAABB() const {
        return {
            { -width * 0.5f, -1.0f, z - thickness * 0.5f },
            { width * 0.5f,  height, z + thickness * 0.5f }
        };
    }

    void draw(const BoxRenderer& box, const Shader& shader) const {
        // Dark anomaly core
        box.draw(shader, Vec3(0.0f, 2.0f, z), Vec3(width, height, thickness), Vec3(0.04f, 0.01f, 0.07f));
        // Glowing purple-red leading edge
        box.draw(shader, Vec3(0.0f, 2.0f, z - thickness * 0.5f - 0.05f), Vec3(width, height, 0.12f), Vec3(0.75f, 0.10f, 0.45f));
    }
};

inline vector<LevelBox> buildSection1Level() {
    vector<LevelBox> level;

    const Vec3 wallColor(0.72f, 0.66f, 0.38f);   // Liminal yellow
    const Vec3 ceilColor(0.55f, 0.52f, 0.35f);
    const Vec3 floorColor(0.42f, 0.39f, 0.25f);
    const Vec3 pipeColor(0.32f, 0.33f, 0.36f);   // Metallic grey
    const Vec3 debrisColor(0.50f, 0.47f, 0.38f); // Fallen ceiling tile
    const Vec3 safeColor(0.18f, 0.68f, 0.32f);   // Exit / Safe Zone green

    // --- Continuous outer corridor shell (z = +10 down to -285, total 295 units) ---
    // Ceiling
    level.push_back({ Vec3(0.0f, 4.25f, -137.5f), Vec3(6.5f, 0.5f, 295.0f), ceilColor });
    // Left Wall
    level.push_back({ Vec3(-3.25f, 2.0f, -137.5f), Vec3(0.5f, 4.5f, 295.0f), wallColor });
    // Right Wall
    level.push_back({ Vec3(3.25f, 2.0f, -137.5f), Vec3(0.5f, 4.5f, 295.0f), wallColor });
    // Back wall behind spawn
    level.push_back({ Vec3(0.0f, 2.0f, 10.0f), Vec3(6.5f, 4.5f, 0.5f), wallColor });
    // End wall behind Safe Zone
    level.push_back({ Vec3(0.0f, 2.0f, -285.0f), Vec3(6.5f, 4.5f, 0.5f), safeColor });

    // =========================================================================
    // ACT 1: z = +10 to -85 (Intro Run)
    // =========================================================================
    level.push_back({ Vec3(0.0f, -0.25f, -1.0f),  Vec3(6.0f, 0.5f, 22.0f), floorColor });  // +10 to -12
    // [GAP 1]: -12 to -16 (4.0)
    level.push_back({ Vec3(0.0f, -0.25f, -26.0f), Vec3(6.0f, 0.5f, 20.0f), floorColor });  // -16 to -36
    // [GAP 2]: -36 to -40.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -51.25f), Vec3(6.0f, 0.5f, 21.5f), floorColor }); // -40.5 to -62
    // [GAP 3]: -62 to -66.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -75.75f), Vec3(6.0f, 0.5f, 18.5f), floorColor }); // -66.5 to -85

    // Act 1 Obstacles
    level.push_back({ Vec3(0.0f, 1.65f, -6.5f),  Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Low pipe (slide)
    level.push_back({ Vec3(0.0f, 0.5f, -21.0f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Debris (jump)
    level.push_back({ Vec3(0.0f, 1.65f, -29.0f), Vec3(6.0f, 0.8f, 1.0f), pipeColor });     // Low pipe (slide)
    level.push_back({ Vec3(-1.4f, 0.55f, -46.0f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Left lane
    level.push_back({ Vec3(1.4f, 0.55f, -53.0f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Right lane
    level.push_back({ Vec3(0.0f, 1.65f, -58.5f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Slide -> Gap 3 combo
    level.push_back({ Vec3(0.0f, 0.5f, -74.0f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Debris hurdle

    // =========================================================================
    // ACT 2: z = -85 to -180 (Escalating Slalom & Combos)
    // =========================================================================
    // [GAP 4]: -85 to -89.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -101.75f), Vec3(6.0f, 0.5f, 24.5f), floorColor }); // -89.5 to -114
    // [GAP 5]: -114 to -118.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -129.25f), Vec3(6.0f, 0.5f, 21.5f), floorColor }); // -118.5 to -140
    // [GAP 6]: -140 to -144.8 (4.8)
    level.push_back({ Vec3(0.0f, -0.25f, -155.4f),  Vec3(6.0f, 0.5f, 21.2f), floorColor }); // -144.8 to -166
    // [GAP 7]: -166 to -170.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -175.25f), Vec3(6.0f, 0.5f, 9.5f), floorColor });  // -170.5 to -180

    // Act 2 Obstacles
    level.push_back({ Vec3(0.0f, 1.65f, -95.0f),  Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Slide
    level.push_back({ Vec3(0.0f, 1.65f, -101.5f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Double slide
    level.push_back({ Vec3(-1.5f, 0.55f, -108.5f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Left block
    level.push_back({ Vec3(1.5f, 0.55f, -124.0f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Right block
    level.push_back({ Vec3(0.0f, 0.5f, -130.5f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Jump
    level.push_back({ Vec3(0.0f, 1.65f, -136.0f), Vec3(6.0f, 0.8f, 0.9f), pipeColor });     // Jump -> Slide -> Gap 6
    level.push_back({ Vec3(-1.4f, 0.55f, -150.5f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Slalom L
    level.push_back({ Vec3(1.4f, 0.55f, -156.5f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Slalom R
    level.push_back({ Vec3(0.0f, 1.65f, -162.5f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Slide -> Gap 7

    // =========================================================================
    // ACT 3: z = -180 to -285 (Final Sprint & Safe Zone)
    // =========================================================================
    // [GAP 8]: -180 to -184.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -195.75f), Vec3(6.0f, 0.5f, 22.5f), floorColor }); // -184.5 to -207
    // [GAP 9]: -207 to -211.8 (4.8)
    level.push_back({ Vec3(0.0f, -0.25f, -222.9f),  Vec3(6.0f, 0.5f, 22.2f), floorColor }); // -211.8 to -234
    // [GAP 10]: -234 to -238.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -248.25f), Vec3(6.0f, 0.5f, 19.5f), floorColor }); // -238.5 to -258
    // [GAP 11]: -258 to -262.5 (4.5)
    level.push_back({ Vec3(0.0f, -0.25f, -273.75f), Vec3(6.0f, 0.5f, 22.5f), floorColor }); // -262.5 to -285

    // Act 3 Obstacles
    level.push_back({ Vec3(0.0f, 0.5f, -189.5f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Jump
    level.push_back({ Vec3(0.0f, 1.65f, -196.0f), Vec3(6.0f, 0.8f, 0.9f), pipeColor });     // Slide
    level.push_back({ Vec3(0.0f, 0.5f, -202.5f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Jump -> Gap 9
    level.push_back({ Vec3(1.5f, 0.55f, -217.5f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Zigzag R
    level.push_back({ Vec3(-1.5f, 0.55f, -223.5f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });  // Zigzag L
    level.push_back({ Vec3(0.0f, 1.65f, -230.0f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Slide -> Gap 10
    level.push_back({ Vec3(0.0f, 1.65f, -244.0f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });     // Low pipe
    level.push_back({ Vec3(0.0f, 0.5f, -251.5f),  Vec3(6.0f, 1.0f, 1.0f), debrisColor });   // Jump -> Gap 11

    // Final blast door frame + safe zone floor pad (z = -276 to -284)
    level.push_back({ Vec3(0.0f, 3.0f, -273.0f), Vec3(6.0f, 2.0f, 0.6f), Vec3(0.25f, 0.25f, 0.28f) });
    level.push_back({ Vec3(0.0f, 0.02f, -279.0f), Vec3(5.8f, 0.04f, 8.0f), safeColor, false });

    return level;
}

inline AABB getSection1SafeZone() {
    return {
        { -3.0f, -0.5f, -284.0f },
        { 3.0f,  4.0f, -275.0f }
    };
}