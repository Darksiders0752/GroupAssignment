#pragma once
#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include "Math3D.h"
#include "World.h"
#include "BoxRenderer.h"
#include "Shader.h"

class Player {
public:
    Vec3 pos{ 0.0f, 0.0f, 4.0f };
    Vec3 vel{ 0.0f, 0.0f, 0.0f };

    float yaw = -90.0f;
    float pitch = 0.0f;
    float mouseSensitivity = 0.12f;

    float radius = 0.35f;
    float standingHeight = 1.8f;
    float crouchHeight = 0.9f;
    float currentHeight = 1.8f;

    float walkSpeed = 5.5f;
    float sprintSpeed = 10.5f;
    float crouchSpeed = 3.2f;
    float slideBoost = 13.0f;
    float jumpVelocity = 7.4f;
    float gravity = 19.5f;

    bool isGrounded = false;
    bool isCrouching = false;
    bool isSliding = false;
    float slideTimer = 0.0f;
    Vec3 slideDir{ 0.0f, 0.0f, -1.0f };

    // --- Wall-Run State ---
    bool isWallRunning = false;
    int wallRunSide = 0; // -1 = wall on left, +1 = wall on right
    Vec3 wallNormal{ 0.0f, 0.0f, 0.0f };
    float wallRunCooldown = 0.0f;
    bool jumpKeyWasDown = false;

    // --- Dynamic Camera Feel ---
    float camRoll = 0.0f;      // Degrees of tilt
    float currentFov = 70.0f;  // Expands during high speed

    float animTime = 0.0f;

    bool thirdPerson = false;
    float thirdPersonDist = 4.2f;
    bool povKeyWasDown = false;

    Vec3 getForward() const {
        float yRad = toRadians(yaw);
        float pRad = toRadians(pitch);
        return Vec3::normalize({
            std::cos(yRad) * std::cos(pRad),
            std::sin(pRad),
            std::sin(yRad) * std::cos(pRad)
            });
    }

    Vec3 getCameraUp() const {
        Vec3 forward = getForward();
        Vec3 right = Vec3::normalize(Vec3::cross(forward, { 0.0f, 1.0f, 0.0f }));
        float r = toRadians(camRoll);
        return Vec3::normalize(Vec3(0.0f, 1.0f, 0.0f) * std::cos(r) + right * std::sin(r));
    }

    Vec3 getEyePosition() const {
        return { pos.x, pos.y + currentHeight - 0.15f, pos.z };
    }

    Vec3 getCameraPosition(const std::vector<LevelBox>& level) const {
        Vec3 eye = getEyePosition();
        if (!thirdPerson) return eye;

        Vec3 forward = getForward();
        Vec3 idealPos = eye - forward * thirdPersonDist + Vec3(0.0f, 0.6f, 0.0f);

        const int steps = 16;
        Vec3 lastSafe = eye;
        for (int i = 1; i <= steps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(steps);
            Vec3 testPos = eye + (idealPos - eye) * t;
            AABB camBox{
                { testPos.x - 0.15f, testPos.y - 0.15f, testPos.z - 0.15f },
                { testPos.x + 0.15f, testPos.y + 0.15f, testPos.z + 0.15f }
            };
            if (wouldCollide(camBox, level)) {
                return lastSafe;
            }
            lastSafe = testPos;
        }
        return idealPos;
    }

    void drawBody(const BoxRenderer& box, const Shader& shader) const {
        if (!thirdPerson) return;

        float faceYawDeg = -yaw + 90.0f;
        float hSpeed = std::sqrt(vel.x * vel.x + vel.z * vel.z);
        bool moving = isGrounded && hSpeed > 0.4f;
        bool sprinting = moving && hSpeed > (walkSpeed + 1.0f);

        // Multi-joint angles (in degrees)
        float bodyLean = 0.0f;
        float bodyRoll = 0.0f;
        float hipHeight = 0.94f;
        float hipBob = 0.0f;

        float lThigh = 0.0f, rThigh = 0.0f;
        float lKnee = 0.0f, rKnee = 0.0f;
        float lAnkle = 0.0f, rAnkle = 0.0f;

        float lShoulder = 0.0f, rShoulder = 0.0f;
        float lElbow = 0.0f, rElbow = 0.0f;

        if (isWallRunning) {
            bodyLean = -24.0f;
            bodyRoll = static_cast<float>(wallRunSide) * 32.0f;
            float phase = animTime * 1.45f;
            float s = std::sin(phase);
            lThigh = s * 46.0f;
            rThigh = -s * 46.0f;
            lKnee = std::max(0.0f, -s) * 58.0f + 16.0f;
            rKnee = std::max(0.0f, s) * 58.0f + 16.0f;
            lShoulder = -s * 38.0f;
            rShoulder = s * 38.0f;
            lElbow = -55.0f;
            rElbow = -55.0f;
        }
        else if (isSliding) {
            bodyLean = 56.0f;
            hipHeight = 0.34f;
            lThigh = -82.0f;
            lKnee = 18.0f;
            lAnkle = 20.0f;
            rThigh = -48.0f;
            rKnee = 75.0f;
            rAnkle = -10.0f;
            lShoulder = 42.0f; lElbow = -35.0f;
            rShoulder = -28.0f; rElbow = -45.0f;
        }
        else if (!isGrounded) {
            bodyLean = -16.0f;
            lThigh = -38.0f; lKnee = 52.0f;
            rThigh = 22.0f; rKnee = 30.0f;
            lShoulder = -50.0f; lElbow = -40.0f;
            rShoulder = 35.0f; rElbow = -30.0f;
        }
        else if (isCrouching) {
            hipHeight = 0.62f;
            bodyLean = -24.0f;
            float phase = moving ? animTime * 0.85f : 0.0f;
            float s = moving ? std::sin(phase) : 0.0f;
            lThigh = -26.0f + s * 28.0f;
            rThigh = -26.0f - s * 28.0f;
            lKnee = 54.0f + std::max(0.0f, -s) * 20.0f;
            rKnee = 54.0f + std::max(0.0f, s) * 20.0f;
            lShoulder = -s * 22.0f; lElbow = -45.0f;
            rShoulder = s * 22.0f; rElbow = -45.0f;
        }
        else if (moving) {
            float amp = sprinting ? 50.0f : 30.0f;
            bodyLean = sprinting ? -19.0f : -6.0f;
            float s = std::sin(animTime);
            hipBob = std::fabs(std::cos(animTime)) * (sprinting ? 0.055f : 0.025f);

            lThigh = s * amp;
            rThigh = -s * amp;
            lKnee = std::max(0.0f, -s) * (sprinting ? 68.0f : 38.0f) + 8.0f;
            rKnee = std::max(0.0f, s) * (sprinting ? 68.0f : 38.0f) + 8.0f;
            lAnkle = (lThigh < 0.0f) ? 10.0f : -12.0f;
            rAnkle = (rThigh < 0.0f) ? 10.0f : -12.0f;

            lShoulder = -s * (amp * 0.9f);
            rShoulder = s * (amp * 0.9f);
            lElbow = sprinting ? (-68.0f + std::max(0.0f, -s) * 20.0f) : -28.0f;
            rElbow = sprinting ? (-68.0f + std::max(0.0f, s) * 20.0f) : -28.0f;
        }
        else {
            // Subtle idle breathing stance
            lKnee = 6.0f; rKnee = 6.0f;
            lElbow = -18.0f; rElbow = -18.0f;
        }

        // Materials & accents
        const Vec3 undersuit(0.09f, 0.10f, 0.12f);
        const Vec3 matteArmor(0.20f, 0.22f, 0.26f);
        const Vec3 lightPlate(0.32f, 0.35f, 0.40f);
        const Vec3 strapDark(0.14f, 0.14f, 0.16f);
        const Vec3 glowCyan(0.18f, 0.92f, 1.00f);
        const Vec3 trailPurple(0.75f, 0.25f, 1.00f);
        const Vec3 skinTone(0.76f, 0.62f, 0.54f);
        const Vec3 accentColor = isWallRunning ? trailPurple : glowCyan;

        Mat4 root = Mat4::mul(
            Mat4::translate({ pos.x, pos.y + hipHeight + hipBob, pos.z }),
            Mat4::rotateY(faceYawDeg + bodyRoll * 0.18f)
        );
        Mat4 torsoBasis = Mat4::mul(root, Mat4::rotateX(bodyLean));

        auto drawPart = [&](const Mat4& parent, const Vec3& offset, const Vec3& scale, const Vec3& color) {
            Mat4 m = Mat4::mul(parent, Mat4::translateScale(offset, scale));
            box.drawMatrix(shader, m, color);
            };

        // --- Pelvis, Belt & Tactical Pouches ---
        drawPart(torsoBasis, { 0.0f, 0.00f, 0.00f }, { 0.31f, 0.13f, 0.19f }, undersuit);
        drawPart(torsoBasis, { 0.0f, 0.03f, 0.00f }, { 0.34f, 0.06f, 0.21f }, strapDark);
        drawPart(torsoBasis, { 0.0f, 0.03f, 0.11f }, { 0.10f, 0.045f, 0.025f }, lightPlate);
        drawPart(torsoBasis, { 0.0f, 0.03f, 0.125f }, { 0.06f, 0.02f, 0.01f }, accentColor);
        drawPart(torsoBasis, { -0.18f, 0.02f, 0.02f }, { 0.06f, 0.09f, 0.11f }, matteArmor);
        drawPart(torsoBasis, { 0.18f, 0.02f, 0.02f }, { 0.06f, 0.09f, 0.11f }, matteArmor);

        // --- Tapered Abdomen & Waist ---
        drawPart(torsoBasis, { 0.0f, 0.16f, 0.00f }, { 0.27f, 0.20f, 0.17f }, undersuit);
        drawPart(torsoBasis, { 0.0f, 0.16f, 0.088f }, { 0.20f, 0.15f, 0.025f }, matteArmor);

        // --- Ribcage / Sculpted Chest Armor ---
        drawPart(torsoBasis, { 0.0f, 0.37f, 0.00f }, { 0.36f, 0.28f, 0.21f }, undersuit);
        drawPart(torsoBasis, { 0.0f, 0.38f, 0.105f }, { 0.31f, 0.22f, 0.045f }, matteArmor);
        drawPart(torsoBasis, { 0.0f, 0.44f, 0.128f }, { 0.24f, 0.09f, 0.02f }, lightPlate);
        drawPart(torsoBasis, { 0.0f, 0.34f, 0.128f }, { 0.07f, 0.12f, 0.018f }, accentColor);
        // Collarbone armor / clavicle straps
        drawPart(torsoBasis, { -0.14f, 0.51f, 0.02f }, { 0.13f, 0.05f, 0.21f }, strapDark);
        drawPart(torsoBasis, { 0.14f, 0.51f, 0.02f }, { 0.13f, 0.05f, 0.21f }, strapDark);

        // --- Back-Mounted Kinetic Thruster Pack ---
        drawPart(torsoBasis, { 0.0f, 0.36f, -0.14f }, { 0.24f, 0.30f, 0.09f }, matteArmor);
        drawPart(torsoBasis, { -0.07f, 0.37f, -0.185f }, { 0.06f, 0.22f, 0.04f }, lightPlate);
        drawPart(torsoBasis, { 0.07f, 0.37f, -0.185f }, { 0.06f, 0.22f, 0.04f }, lightPlate);
        drawPart(torsoBasis, { 0.0f, 0.36f, -0.19f }, { 0.03f, 0.20f, 0.02f }, accentColor);

        // --- Neck, Jaw & Contoured Tactical Helmet ---
        drawPart(torsoBasis, { 0.0f, 0.56f, 0.00f }, { 0.11f, 0.11f, 0.11f }, undersuit);
        // Lower face / jawline
        drawPart(torsoBasis, { 0.0f, 0.65f, 0.04f }, { 0.16f, 0.09f, 0.14f }, skinTone);
        // Helmet cranium
        drawPart(torsoBasis, { 0.0f, 0.74f, -0.01f }, { 0.22f, 0.20f, 0.24f }, matteArmor);
        drawPart(torsoBasis, { 0.0f, 0.84f, -0.02f }, { 0.16f, 0.04f, 0.20f }, lightPlate);
        // Panoramic curved visor
        drawPart(torsoBasis, { 0.0f, 0.73f, 0.105f }, { 0.20f, 0.065f, 0.03f }, accentColor);
        // Side comms earpieces
        drawPart(torsoBasis, { -0.115f, 0.72f, 0.00f }, { 0.03f, 0.09f, 0.09f }, lightPlate);
        drawPart(torsoBasis, { 0.115f, 0.72f, 0.00f }, { 0.03f, 0.09f, 0.09f }, lightPlate);

        // High-speed energy ribbon trail
        if (isWallRunning || isSliding || hSpeed > (walkSpeed + 1.5f)) {
            float trailLen = isWallRunning ? 1.5f : (isSliding ? 1.15f : 0.8f);
            drawPart(torsoBasis, { 0.0f, 0.36f, -0.22f - trailLen * 0.5f }, { 0.06f, 0.04f, trailLen }, trailPurple);
        }

        // --- Multi-Jointed Arms (Shoulder -> Upper Arm -> Elbow -> Forearm -> Glove) ---
        auto drawArm = [&](float xSide, float shAngle, float elAngle) {
            Mat4 shoulder = Mat4::mul(
                torsoBasis,
                Mat4::mul(Mat4::translate({ xSide * 0.23f, 0.46f, 0.0f }), Mat4::rotateX(shAngle))
            );
            // Shoulder pauldron
            drawPart(shoulder, { xSide * 0.02f, 0.01f, 0.0f }, { 0.13f, 0.11f, 0.14f }, lightPlate);
            // Upper arm (bicep)
            drawPart(shoulder, { 0.0f, -0.13f, 0.0f }, { 0.095f, 0.24f, 0.095f }, undersuit);

            // Elbow pivot
            Mat4 elbow = Mat4::mul(
                shoulder,
                Mat4::mul(Mat4::translate({ 0.0f, -0.25f, 0.0f }), Mat4::rotateX(elAngle))
            );
            // Elbow pad
            drawPart(elbow, { 0.0f, 0.0f, -0.04f }, { 0.08f, 0.07f, 0.04f }, matteArmor);
            // Forearm bracer
            drawPart(elbow, { 0.0f, -0.12f, 0.0f }, { 0.082f, 0.23f, 0.085f }, matteArmor);
            drawPart(elbow, { xSide * 0.042f, -0.12f, 0.0f }, { 0.015f, 0.13f, 0.03f }, accentColor);
            // Tactical glove / hand
            drawPart(elbow, { 0.0f, -0.26f, 0.01f }, { 0.07f, 0.08f, 0.085f }, strapDark);
            };
        drawArm(-1.0f, lShoulder, lElbow);
        drawArm(1.0f, rShoulder, rElbow);

        // --- Multi-Jointed Legs (Hip -> Thigh -> Knee -> Shin/Calf -> Ankle/Boot) ---
        auto drawLeg = [&](float xSide, float thAngle, float knAngle, float anAngle) {
            Mat4 hip = Mat4::mul(
                root,
                Mat4::mul(Mat4::translate({ xSide * 0.105f, -0.04f, 0.0f }), Mat4::rotateX(thAngle))
            );
            // Thigh
            drawPart(hip, { 0.0f, -0.19f, 0.0f }, { 0.145f, 0.36f, 0.15f }, undersuit);
            // Thigh strap & plate
            drawPart(hip, { xSide * 0.075f, -0.16f, 0.0f }, { 0.02f, 0.14f, 0.11f }, matteArmor);

            // Knee pivot
            Mat4 knee = Mat4::mul(
                hip,
                Mat4::mul(Mat4::translate({ 0.0f, -0.38f, 0.0f }), Mat4::rotateX(knAngle))
            );
            // Knee pad
            drawPart(knee, { 0.0f, 0.0f, 0.068f }, { 0.10f, 0.10f, 0.045f }, lightPlate);
            // Shin / Calf
            drawPart(knee, { 0.0f, -0.19f, 0.0f }, { 0.115f, 0.36f, 0.12f }, matteArmor);
            drawPart(knee, { 0.0f, -0.20f, -0.062f }, { 0.04f, 0.18f, 0.015f }, accentColor);

            // Ankle & contoured boot pivot
            Mat4 ankle = Mat4::mul(
                knee,
                Mat4::mul(Mat4::translate({ 0.0f, -0.39f, 0.0f }), Mat4::rotateX(anAngle))
            );
            drawPart(ankle, { 0.0f, -0.04f, 0.04f }, { 0.125f, 0.09f, 0.22f }, undersuit);
            drawPart(ankle, { 0.0f, -0.075f, 0.045f }, { 0.132f, 0.03f, 0.23f }, lightPlate);
            };
        drawLeg(-1.0f, lThigh, lKnee, lAnkle);
        drawLeg(1.0f, rThigh, rKnee, rAnkle);
    }

    AABB getAABB(float heightOverride = -1.0f) const {
        float h = (heightOverride > 0.0f) ? heightOverride : currentHeight;
        return {
            { pos.x - radius, pos.y,     pos.z - radius },
            { pos.x + radius, pos.y + h, pos.z + radius }
        };
    }

    void processMouse(float xoffset, float yoffset) {
        yaw += xoffset * mouseSensitivity;
        pitch += yoffset * mouseSensitivity;
        if (pitch > 89.0f)  pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;
    }

    void reset(const Vec3& spawnPos) {
        pos = spawnPos;
        vel = { 0.0f, 0.0f, 0.0f };
        yaw = -90.0f;
        pitch = 0.0f;
        currentHeight = standingHeight;
        isGrounded = false;
        isCrouching = false;
        isSliding = false;
        isWallRunning = false;
        wallRunSide = 0;
        wallRunCooldown = 0.0f;
        camRoll = 0.0f;
        currentFov = 70.0f;
        slideTimer = 0.0f;
        animTime = 0.0f;
    }

    void update(GLFWwindow* window, float dt, const std::vector<LevelBox>& level) {
        bool povKeyDown = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
        if (povKeyDown && !povKeyWasDown) {
            thirdPerson = !thirdPerson;
        }
        povKeyWasDown = povKeyDown;

        if (wallRunCooldown > 0.0f) wallRunCooldown -= dt;

        float yRad = toRadians(yaw);
        Vec3 flatForward = Vec3::normalize({ std::cos(yRad), 0.0f, std::sin(yRad) });
        Vec3 flatRight = Vec3::normalize(Vec3::cross(flatForward, { 0.0f, 1.0f, 0.0f }));

        Vec3 wishDir{ 0.0f, 0.0f, 0.0f };
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) wishDir += flatForward;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) wishDir -= flatForward;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) wishDir += flatRight;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) wishDir -= flatRight;

        bool hasInput = Vec3::length(wishDir) > 0.001f;
        if (hasInput) wishDir = Vec3::normalize(wishDir);

        bool wantsSprint = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
        bool wantsCrouch = (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) ||
            (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS);
        bool jumpDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        bool jumpPressed = jumpDown && !jumpKeyWasDown;
        jumpKeyWasDown = jumpDown;

        if (wantsCrouch && !isCrouching && wantsSprint && isGrounded && hasInput) {
            isSliding = true;
            slideTimer = 0.65f;
            slideDir = wishDir;
        }

        bool canStand = !wouldCollide(getAABB(standingHeight), level);
        if (wantsCrouch) {
            isCrouching = true;
        }
        else if (canStand) {
            isCrouching = false;
            isSliding = false;
        }

        float targetHeight = isCrouching ? crouchHeight : standingHeight;
        currentHeight += (targetHeight - currentHeight) * (dt * 14.0f > 1.0f ? 1.0f : dt * 14.0f);

        // --- Detect Wall-Run (axis-aligned side probes) ---
        isWallRunning = false;
        wallRunSide = 0;
        if (!isGrounded && wallRunCooldown <= 0.0f && pos.y < 3.6f && glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            float probeDist = radius + 0.25f;
            AABB leftWallProbe{
                { pos.x - probeDist - 0.1f, pos.y + 0.35f, pos.z - 0.15f },
                { pos.x - radius + 0.02f,   pos.y + 1.45f, pos.z + 0.15f }
            };
            AABB rightWallProbe{
                { pos.x + radius - 0.02f,   pos.y + 0.35f, pos.z - 0.15f },
                { pos.x + probeDist + 0.1f, pos.y + 1.45f, pos.z + 0.15f }
            };

            if (wouldCollide(leftWallProbe, level)) {
                isWallRunning = true;
                wallRunSide = -1;
                wallNormal = { 1.0f, 0.0f, 0.0f };
            }
            else if (wouldCollide(rightWallProbe, level)) {
                isWallRunning = true;
                wallRunSide = 1;
                wallNormal = { -1.0f, 0.0f, 0.0f };
            }
        }

        if (isWallRunning) {
            Vec3 alongWall = flatForward - wallNormal * Vec3::dot(flatForward, wallNormal);
            if (Vec3::length(alongWall) > 0.01f) {
                alongWall = Vec3::normalize(alongWall);
            }
            else {
                alongWall = { 0.0f, 0.0f, -1.0f };
            }

            float wallSpeed = sprintSpeed * 1.15f;
            vel.x = alongWall.x * wallSpeed;
            vel.z = alongWall.z * wallSpeed;

            if (vel.y < -1.2f) vel.y = -1.2f;
            if (vel.y > 0.5f) vel.y = 0.5f;
            vel.y -= (gravity * 0.20f) * dt;

            if (jumpPressed) {
                vel.y = jumpVelocity * 1.0f;
                vel.x = wallNormal.x * 7.2f;
                vel.z += alongWall.z * 2.0f;
                isWallRunning = false;
                wallRunCooldown = 0.24f;
            }
        }
        else if (isSliding) {
            slideTimer -= dt;
            float speed = slideBoost * (0.4f + 0.6f * (slideTimer / 0.65f));
            vel.x = slideDir.x * speed;
            vel.z = slideDir.z * speed;
            if (slideTimer <= 0.0f) isSliding = false;
            vel.y -= gravity * dt;
        }
        else {
            float targetSpeed = isCrouching ? crouchSpeed : (wantsSprint ? sprintSpeed : walkSpeed);
            vel.x = wishDir.x * targetSpeed;
            vel.z = wishDir.z * targetSpeed;
            vel.y -= gravity * dt;
        }

        if (jumpPressed && isGrounded) {
            vel.y = jumpVelocity;
            isGrounded = false;
            isSliding = false;
        }

        const int subSteps = 4;
        float subDt = dt / static_cast<float>(subSteps);
        isGrounded = false;
        for (int i = 0; i < subSteps; ++i) {
            pos.x += vel.x * subDt;
            resolveAxis(level, 0);

            pos.z += vel.z * subDt;
            resolveAxis(level, 2);

            pos.y += vel.y * subDt;
            resolveAxis(level, 1);
        }

        float targetRoll = isWallRunning ? (static_cast<float>(wallRunSide) * 13.0f) : 0.0f;
        camRoll += (targetRoll - camRoll) * (dt * 10.0f > 1.0f ? 1.0f : dt * 10.0f);

        float hSpeed = std::sqrt(vel.x * vel.x + vel.z * vel.z);
        float targetFov = 70.0f + ((hSpeed > walkSpeed) ? (hSpeed - walkSpeed) * 2.2f : 0.0f);
        if (targetFov > 88.0f) targetFov = 88.0f;
        currentFov += (targetFov - currentFov) * (dt * 8.0f > 1.0f ? 1.0f : dt * 8.0f);

        if ((isGrounded || isWallRunning) && hSpeed > 0.2f && !isSliding) {
            animTime += dt * (hSpeed * 1.45f);
        }

        if (pos.y < -15.0f) {
            reset({ 0.0f, 0.0f, 4.0f });
        }
    }

private:
    bool wouldCollide(const AABB& box, const std::vector<LevelBox>& level) const {
        for (const auto& b : level) {
            if (b.collidable && box.overlaps(b.getAABB())) return true;
        }
        return false;
    }

    void resolveAxis(const std::vector<LevelBox>& level, int axis) {
        AABB pBox = getAABB();
        for (const auto& b : level) {
            if (!b.collidable) continue;
            AABB wBox = b.getAABB();
            if (!pBox.overlaps(wBox)) continue;

            if (axis == 0) {
                if (vel.x > 0.0f) pos.x = wBox.min.x - radius;
                else if (vel.x < 0.0f) pos.x = wBox.max.x + radius;
                vel.x = 0.0f;
            }
            else if (axis == 2) {
                if (vel.z > 0.0f) pos.z = wBox.min.z - radius;
                else if (vel.z < 0.0f) pos.z = wBox.max.z + radius;
                vel.z = 0.0f;
            }
            else if (axis == 1) {
                if (vel.y > 0.0f) {
                    pos.y = wBox.min.y - currentHeight;
                    vel.y = 0.0f;
                }
                else if (vel.y < 0.0f) {
                    pos.y = wBox.max.y;
                    vel.y = 0.0f;
                    isGrounded = true;
                }
            }
            pBox = getAABB();
        }
    }
};