
#pragma once

#include "EPosition.h"
#include <algorithm>
#include <cmath>
#include<shared_mutex>
#include<memory>
class MyCamera
{
private:
    static constexpr float MIN_FOV = 1.0f;
    static constexpr float MAX_FOV = 120.0f;

    static constexpr float DEG_TO_RAD = 0.0174532925f;
    static constexpr float RAD_TO_DEG = 57.2957795f;

private:
    Vec3 m_pos{0,0,0};
    Vec3 m_forward{ 0.0f, 1.0f, 0.0f };
    Vec3 m_up_axis{ 0.0f, 0.0f, 1.0f };

    float m_sen{ 1.0f };
    float m_fov{ 45.0f };

    float m_yaw{ 90.0f };
    float m_pitch{ 0.0f };

    int m_width{1500};
    int m_height{750};
private:
    std::shared_mutex m_mutex{};
private:
    static Vec3 NormalizeDirection(const Vec3& direction)
    {
        float lengthSquared =
            direction.x * direction.x +
            direction.y * direction.y +
            direction.z * direction.z;

        if (lengthSquared <= 0.000001f)
            return { 0.0f, 1.0f, 0.0f };

        return direction * (1.0f / std::sqrt(lengthSquared));
    }

    Vec3 GetForward() const
    {
        return m_forward;
    }

    Vec3 GetRight() const
    {
        return Vec3::Cross(m_forward, m_up_axis).Normalized();
    }

    void Translate(const Vec3& direction, float deltaTime)
    {
        Vec3 offset = direction * (m_sen * deltaTime);

        m_pos += offset;
    }

public:
    MyCamera() = default;

    MyCamera(
        Vec3 pos,
        Vec3 forward,
        Vec3 up_axis,
        float fov,
        int width,
        int height
    )
        : m_pos(pos),
        m_up_axis(up_axis.Normalized()),
        m_fov(std::clamp(fov, MIN_FOV, MAX_FOV)),
        m_width(width),
        m_height(height)
    {
        SetForward(forward);
    }

    // Sensitivity: movement speed and rotation sensitivity
    MyCamera& SetSensitivity(float sen)
    {
        m_sen = sen > 0.0f ? sen : 0.0f;
        return *this;
    }

    // Field of View (Vertical FOV)
    MyCamera& SetFOV(float fov)
    {
        m_fov = std::clamp(fov, MIN_FOV, MAX_FOV);
        return *this;
    }

    // Position
    MyCamera& SetPosition(Vec3 pos)
    {
        m_pos = pos;
        return *this;
    }

    // Forward direction
    MyCamera& SetForward(Vec3 forward)
    {
        m_forward = NormalizeDirection(forward);

        // Synchronize Yaw and Pitch with Forward
        m_yaw = std::atan2(
            m_forward.y,
            m_forward.x
        ) * RAD_TO_DEG;

        m_pitch = std::asin(
            std::clamp(m_forward.z, -1.0f, 1.0f)
        ) * RAD_TO_DEG;

        return *this;
    }

    // Up axis
    MyCamera& SetUpAxis(Vec3 up_axis)
    {
        m_up_axis = up_axis.Normalized();
        return *this;
    }

    // Resolution
    MyCamera& SetResolution(int width, int height)
    {
        m_width = width;
        m_height = height;
        return *this;
    }

    // Vertical movement (Z-Up)
    MyCamera& MoveUp(float deltaTime = 1.0f)
    {
        Translate(m_up_axis, deltaTime);
        return *this;
    }

    MyCamera& MoveDown(float deltaTime = 1.0f)
    {
        Translate(m_up_axis * -1.0f, deltaTime);
        return *this;
    }

    // Horizontal movement
    MyCamera& MoveRight(float deltaTime = 1.0f)
    {
        Translate(GetRight(), deltaTime);
        return *this;
    }

    MyCamera& MoveLeft(float deltaTime = 1.0f)
    {
        Translate(GetRight() * -1.0f, deltaTime);
        return *this;
    }

    // Forward / Backward movement
    MyCamera& MoveFront(float deltaTime = 1.0f)
    {
        Translate(GetForward(), deltaTime);
        return *this;
    }

    MyCamera& MoveBack(float deltaTime = 1.0f)
    {
        Translate(GetForward() * -1.0f, deltaTime);
        return *this;
    }

    // Camera rotation
    MyCamera& Rotate(float deltaX, float deltaY)
    {
        m_yaw += deltaX * m_sen;
        m_pitch += deltaY * m_sen;

        m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);

        float yaw = m_yaw * DEG_TO_RAD;
        float pitch = m_pitch * DEG_TO_RAD;

        m_forward =
        {
            std::cos(yaw) * std::cos(pitch),
            std::sin(yaw) * std::cos(pitch),
            std::sin(pitch)
        };

        m_forward = NormalizeDirection(m_forward);

        return *this;
    }

    // Zoom
    MyCamera& Zoom(float amount)
    {
        m_fov = std::clamp(
            m_fov - amount,
            MIN_FOV,
            MAX_FOV
        );

        return *this;
    }

    // Getters
    const Vec3& GetPosition() const { return m_pos; }
    const Vec3& GetForwardDirection() const { return m_forward; }
    const Vec3& GetUpAxis() const { return m_up_axis; }

    float GetSensitivity() const { return m_sen; }
    float GetFOV() const { return m_fov; }

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

    float GetAspectRatio() const
    {
        return m_height > 0
            ? static_cast<float>(m_width) / m_height
            : 0.0f;
    }

    Vec3 GetRightDirection() const
    {
        return GetRight();
    }
    std::shared_mutex& GetMutex()
    {
        return m_mutex;
    }
};
using CameraPointer = std::shared_ptr<MyCamera>;