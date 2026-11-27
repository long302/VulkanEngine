#pragma once
struct Vec3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3& v) const
    {
        return { x + v.x, y + v.y, z + v.z };
    }

    Vec3 operator-(const Vec3& v) const
    {
        return { x - v.x, y - v.y, z - v.z };
    }

    Vec3 operator*(float scalar) const
    {
        return { x * scalar, y * scalar, z * scalar };
    }

    Vec3& operator+=(const Vec3& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }

    float Length() const
    {
        return sqrt(x * x + y * y + z * z);
    }

    Vec3 Normalized() const
    {
        float len = Length();

        if (len <= 0.00001f)
            return {};

        return { x / len, y / len, z / len };
    }

    static Vec3 Cross(const Vec3& a, const Vec3& b)
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    static float Dot(const Vec3& a, const Vec3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
};
class EPosition
{
private:
    Vec3 position{};

public:
    EPosition() = default;

    EPosition(float x, float y, float z)
        : position{ x, y, z } {}

    explicit EPosition(const Vec3& position)
        : position(position) {}

    // Getters
    float GetX() const { return position.x; }
    float GetY() const { return position.y; }
    float GetZ() const { return position.z; }

    const Vec3& GetPosition() const
    {
        return position;
    }

    // Setters
    EPosition& SetX(float x)
    {
        position.x = x;
        return *this;
    }

    EPosition& SetY(float y)
    {
        position.y = y;
        return *this;
    }

    EPosition& SetZ(float z)
    {
        position.z = z;
        return *this;
    }

    EPosition& SetPosition(const Vec3& position)
    {
        this->position = position;
        return *this;
    }

    EPosition& SetPosition(float x, float y, float z)
    {
        position = { x, y, z };
        return *this;
    }
};