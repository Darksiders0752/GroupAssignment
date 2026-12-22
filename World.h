#pragma once
#include <vector>
#include "Math3D.h"
#include "Shader.h"
#include "BoxRenderer.h"
using namespace std;

struct AABB {
    Vec3 min;
    Vec3 max;

    bool overlaps(const AABB& o) const {
        return (min.x < o.max.x && max.x > o.min.x) &&
            (min.y < o.max.y && max.y > o.min.y) &&
            (min.z < o.max.z && max.z > o.min.z);
    }
};

struct LevelBox {
    Vec3 pos;
    Vec3 scale;
    Vec3 color;
    bool collidable = true;

    AABB getAABB() const {
        Vec3 half = scale * 0.5f;
        return { pos - half, pos + half };
    }
};

inline void drawLevel(const vector<LevelBox>& boxes, const BoxRenderer& renderer, const Shader& shader) {
    for (const auto& b : boxes) {
        renderer.draw(shader, b.pos, b.scale, b.color);
    }
}