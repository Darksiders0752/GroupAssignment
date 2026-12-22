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
        // Glowing purple-red leading edge so you can spot it clearly when turning around or in 3rd-person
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

    // --- Continuous outer corridor shell (z = +10 down to -95) ---
    // Ceiling
    level.push_back({ Vec3(0.0f, 4.25f, -42.5f), Vec3(6.5f, 0.5f, 105.0f), ceilColor });
    // Left Wall
    level.push_back({ Vec3(-3.25f, 2.0f, -42.5f), Vec3(0.5f, 4.5f, 105.0f), wallColor });
    // Right Wall
    level.push_back({ Vec3(3.25f, 2.0f, -42.5f), Vec3(0.5f, 4.5f, 105.0f), wallColor });
    // Back wall behind spawn
    level.push_back({ Vec3(0.0f, 2.0f, 10.0f), Vec3(6.5f, 4.5f, 0.5f), wallColor });
    // End wall behind Safe Zone
    level.push_back({ Vec3(0.0f, 2.0f, -95.0f), Vec3(6.5f, 4.5f, 0.5f), safeColor });

    // --- Floor segments (leaving gaps to jump over!) ---
    // Segment 1: Spawn area (z = +10 to -12)
    level.push_back({ Vec3(0.0f, -0.25f, -1.0f), Vec3(6.0f, 0.5f, 22.0f), floorColor });

    // [GAP 1]: z = -12 to -16 (4 units wide — easy sprint jump)

    // Segment 2: (z = -16 to -36)
    level.push_back({ Vec3(0.0f, -0.25f, -26.0f), Vec3(6.0f, 0.5f, 20.0f), floorColor });

    // [GAP 2]: z = -36 to -40.5 (4.5 units wide)

    // Segment 3: (z = -40.5 to -62)
    level.push_back({ Vec3(0.0f, -0.25f, -51.25f), Vec3(6.0f, 0.5f, 21.5f), floorColor });

    // [GAP 3]: z = -62 to -66.5 (4.5 units wide)

    // Segment 4: Final sprint & Safe Zone (z = -66.5 to -95)
    level.push_back({ Vec3(0.0f, -0.25f, -80.75f), Vec3(6.0f, 0.5f, 28.5f), floorColor });

    // --- Obstacles ---
    // 1. Low pipe (slide/crouch under; bottom at y = 1.25)
    level.push_back({ Vec3(0.0f, 1.65f, -6.5f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });

    // 2. Waist-high debris block (jump/vault over)
    level.push_back({ Vec3(0.0f, 0.5f, -21.0f), Vec3(6.0f, 1.0f, 1.0f), debrisColor });

    // 3. Collapsed ceiling tile slab on the left + low pipe on the right -> clear slide path
    level.push_back({ Vec3(0.0f, 1.65f, -29.0f), Vec3(6.0f, 0.8f, 1.0f), pipeColor });

    // 4. Stepped fallen debris (left lane then right lane)
    level.push_back({ Vec3(-1.4f, 0.55f, -46.0f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });
    level.push_back({ Vec3(1.4f, 0.55f, -53.0f), Vec3(2.8f, 1.1f, 1.2f), debrisColor });

    // 5. Low pipe right before Gap 3 (slide -> jump combo!)
    level.push_back({ Vec3(0.0f, 1.65f, -58.5f), Vec3(6.0f, 0.8f, 0.8f), pipeColor });

    // 6. Final blast door frame (high frame + safe zone floor pad at z = -86 to -94)
    level.push_back({ Vec3(0.0f, 3.0f, -83.0f), Vec3(6.0f, 2.0f, 0.6f), Vec3(0.25f, 0.25f, 0.28f) });
    level.push_back({ Vec3(0.0f, 0.02f, -89.0f), Vec3(5.8f, 0.04f, 8.0f), safeColor, false });

    return level;
}

inline AABB getSection1SafeZone() {
    return {
        { -3.0f, -0.5f, -94.0f },
        { 3.0f,  4.0f, -85.0f }
    };
}