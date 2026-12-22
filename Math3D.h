#pragma once
#include <cmath>

constexpr float PI = 3.14159265359f;

inline float toRadians(float degrees) {
    return degrees * (PI / 180.0f);
}

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }

    static float dot(const Vec3& a, const Vec3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    static Vec3 cross(const Vec3& a, const Vec3& b) {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    static float length(const Vec3& v) {
        return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    }

    static Vec3 normalize(const Vec3& v) {
        float len = length(v);
        if (len > 0.00001f) {
            return { v.x / len, v.y / len, v.z / len };
        }
        return { 0.0f, 0.0f, 0.0f };
    }
};

// Column-major 4x4 matrix (matches OpenGL layout directly)
struct Mat4 {
    float m[16] = {};

    static Mat4 identity() {
        Mat4 res;
        res.m[0] = res.m[5] = res.m[10] = res.m[15] = 1.0f;
        return res;
    }

    static Mat4 translate(const Vec3& t) {
        Mat4 res = identity();
        res.m[12] = t.x;
        res.m[13] = t.y;
        res.m[14] = t.z;
        return res;
    }

    static Mat4 scale(const Vec3& s) {
        Mat4 res = identity();
        res.m[0] = s.x;
        res.m[5] = s.y;
        res.m[10] = s.z;
        return res;
    }

    static Mat4 translateScale(const Vec3& t, const Vec3& s) {
        Mat4 res = identity();
        res.m[0] = s.x;
        res.m[5] = s.y;
        res.m[10] = s.z;
        res.m[12] = t.x;
        res.m[13] = t.y;
        res.m[14] = t.z;
        return res;
    }

    static Mat4 rotateX(float deg) {
        Mat4 res = identity();
        float r = toRadians(deg);
        float c = std::cos(r), s = std::sin(r);
        res.m[5] = c;  res.m[9] = -s;
        res.m[6] = s;  res.m[10] = c;
        return res;
    }

    static Mat4 rotateY(float deg) {
        Mat4 res = identity();
        float r = toRadians(deg);
        float c = std::cos(r), s = std::sin(r);
        res.m[0] = c; res.m[8] = s;
        res.m[2] = -s; res.m[10] = c;
        return res;
    }

    static Mat4 mul(const Mat4& a, const Mat4& b) {
        Mat4 res;
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                res.m[col * 4 + row] =
                    a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                    a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                    a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                    a.m[3 * 4 + row] * b.m[col * 4 + 3];
            }
        }
        return res;
    }

    static Mat4 perspective(float fovDeg, float aspect, float nearZ, float farZ) {
        Mat4 res;
        float tanHalf = std::tan(toRadians(fovDeg) * 0.5f);
        res.m[0] = 1.0f / (aspect * tanHalf);
        res.m[5] = 1.0f / tanHalf;
        res.m[10] = -(farZ + nearZ) / (farZ - nearZ);
        res.m[11] = -1.0f;
        res.m[14] = -(2.0f * farZ * nearZ) / (farZ - nearZ);
        return res;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = Vec3::normalize(target - eye);
        Vec3 s = Vec3::normalize(Vec3::cross(f, up));
        Vec3 u = Vec3::cross(s, f);

        Mat4 res = identity();
        res.m[0] = s.x;  res.m[4] = s.y;  res.m[8] = s.z;
        res.m[1] = u.x;  res.m[5] = u.y;  res.m[9] = u.z;
        res.m[2] = -f.x; res.m[6] = -f.y; res.m[10] = -f.z;
        res.m[12] = -Vec3::dot(s, eye);
        res.m[13] = -Vec3::dot(u, eye);
        res.m[14] = Vec3::dot(f, eye);
        return res;
    }
};