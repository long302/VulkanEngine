#pragma once

#include"EPosition.h"

#include <algorithm>
#include <cmath>

// -------------------------------------------------
// Shape Type
// -------------------------------------------------

enum class ShapeType
{
    NONE,
    CUBE,
    SPHERE,
    CAPSULE
};

class EShape
{
private:

    ShapeType m_type = ShapeType::NONE;

    // Cube: Half Width, Half Depth, Half Height
    Vec3 m_halfExtents{};

    // Sphere / Capsule radius
    float m_radius = 0.0f;

    // Capsule: Half length of center segment
    float m_halfSegment = 0.0f;

public:

    EShape() = default;

    // -------------------------------------------------
    // Factory
    // -------------------------------------------------

    static EShape Cube(const Vec3& halfExtents)
    {
        EShape shape;

        shape.m_type = ShapeType::CUBE;
        shape.m_halfExtents = {
            std::max(0.0f, halfExtents.x),
            std::max(0.0f, halfExtents.y),
            std::max(0.0f, halfExtents.z)
        };

        return shape;
    }

    static EShape Sphere(float radius)
    {
        EShape shape;

        shape.m_type = ShapeType::SPHERE;
        shape.m_radius = std::max(0.0f, radius);

        return shape;
    }

    static EShape Capsule(float radius, float halfSegment)
    {
        EShape shape;

        shape.m_type = ShapeType::CAPSULE;
        shape.m_radius = std::max(0.0f, radius);
        shape.m_halfSegment = std::max(0.0f, halfSegment);

        return shape;
    }

    // -------------------------------------------------
    // Getters
    // -------------------------------------------------

    ShapeType GetType() const
    {
        return m_type;
    }

    const Vec3& GetHalfExtents() const
    {
        return m_halfExtents;
    }

    float GetRadius() const
    {
        return m_radius;
    }

    float GetHalfSegment() const
    {
        return m_halfSegment;
    }

    // -------------------------------------------------
    // Collision Detection
    // -------------------------------------------------

    static bool CheckCollision(
        const EPosition& pos1,
        const EShape& shape1,
        const EPosition& pos2,
        const EShape& shape2)
    {
        if (shape1.m_type == ShapeType::NONE ||
            shape2.m_type == ShapeType::NONE)
        {
            return false;
        }

        Vec3 a = {
            pos1.GetX(),
            pos1.GetY(),
            pos1.GetZ()
        };

        Vec3 b = {
            pos2.GetX(),
            pos2.GetY(),
            pos2.GetZ()
        };

        switch (shape1.m_type)
        {
        case ShapeType::CUBE:

            switch (shape2.m_type)
            {
            case ShapeType::CUBE:
                return CubeCube(a, shape1, b, shape2);

            case ShapeType::SPHERE:
                return CubeSphere(a, shape1, b, shape2);

            case ShapeType::CAPSULE:
                return CubeCapsule(a, shape1, b, shape2);

            default:
                return false;
            }

        case ShapeType::SPHERE:

            switch (shape2.m_type)
            {
            case ShapeType::CUBE:
                return CubeSphere(b, shape2, a, shape1);

            case ShapeType::SPHERE:
                return SphereSphere(a, shape1, b, shape2);

            case ShapeType::CAPSULE:
                return SphereCapsule(a, shape1, b, shape2);

            default:
                return false;
            }

        case ShapeType::CAPSULE:

            switch (shape2.m_type)
            {
            case ShapeType::CUBE:
                return CubeCapsule(b, shape2, a, shape1);

            case ShapeType::SPHERE:
                return SphereCapsule(b, shape2, a, shape1);

            case ShapeType::CAPSULE:
                return CapsuleCapsule(a, shape1, b, shape2);

            default:
                return false;
            }

        default:
            return false;
        }
    }

private:

    // -------------------------------------------------
    // Vector Utilities
    // -------------------------------------------------

    static Vec3 Add(const Vec3& a, const Vec3& b)
    {
        return {
            a.x + b.x,
            a.y + b.y,
            a.z + b.z
        };
    }

    static Vec3 Sub(const Vec3& a, const Vec3& b)
    {
        return {
            a.x - b.x,
            a.y - b.y,
            a.z - b.z
        };
    }

    static Vec3 Mul(const Vec3& v, float s)
    {
        return {
            v.x * s,
            v.y * s,
            v.z * s
        };
    }

    static float Dot(const Vec3& a, const Vec3& b)
    {
        return a.x * b.x +
            a.y * b.y +
            a.z * b.z;
    }

    static float LengthSq(const Vec3& v)
    {
        return Dot(v, v);
    }

    static float DistanceSq(const Vec3& a, const Vec3& b)
    {
        return LengthSq(Sub(a, b));
    }

    // -------------------------------------------------
    // Closest Point: AABB
    // -------------------------------------------------

    static Vec3 ClosestPointAABB(
        const Vec3& point,
        const Vec3& center,
        const Vec3& halfExtents)
    {
        return {
            std::clamp(
                point.x,
                center.x - halfExtents.x,
                center.x + halfExtents.x
            ),

            std::clamp(
                point.y,
                center.y - halfExtents.y,
                center.y + halfExtents.y
            ),

            std::clamp(
                point.z,
                center.z - halfExtents.z,
                center.z + halfExtents.z
            )
        };
    }

    // -------------------------------------------------
    // Closest Point: Segment
    // -------------------------------------------------

    static Vec3 ClosestPointSegment(
        const Vec3& point,
        const Vec3& start,
        const Vec3& end)
    {
        Vec3 ab = Sub(end, start);

        float lengthSq = LengthSq(ab);

        if (lengthSq <= 1e-8f)
            return start;

        float t = Dot(Sub(point, start), ab) / lengthSq;

        t = std::clamp(t, 0.0f, 1.0f);

        return Add(start, Mul(ab, t));
    }

    // -------------------------------------------------
    // Capsule Segment (Z-Up)
    // -------------------------------------------------

    static void GetCapsuleSegment(
        const Vec3& center,
        const EShape& capsule,
        Vec3& start,
        Vec3& end)
    {
        start = {
            center.x,
            center.y,
            center.z - capsule.m_halfSegment
        };

        end = {
            center.x,
            center.y,
            center.z + capsule.m_halfSegment
        };
    }

    // -------------------------------------------------
    // Cube - Cube
    // -------------------------------------------------

    static bool CubeCube(
        const Vec3& a,
        const EShape& sa,
        const Vec3& b,
        const EShape& sb)
    {
        Vec3 d = Sub(a, b);

        return
            std::abs(d.x) <=
            sa.m_halfExtents.x + sb.m_halfExtents.x &&

            std::abs(d.y) <=
            sa.m_halfExtents.y + sb.m_halfExtents.y &&

            std::abs(d.z) <=
            sa.m_halfExtents.z + sb.m_halfExtents.z;
    }

    // -------------------------------------------------
    // Cube - Sphere
    // -------------------------------------------------

    static bool CubeSphere(
        const Vec3& cubePos,
        const EShape& cube,
        const Vec3& spherePos,
        const EShape& sphere)
    {
        Vec3 closest = ClosestPointAABB(
            spherePos,
            cubePos,
            cube.m_halfExtents
        );

        return DistanceSq(closest, spherePos)
            <= sphere.m_radius * sphere.m_radius;
    }

    // -------------------------------------------------
    // Sphere - Sphere
    // -------------------------------------------------

    static bool SphereSphere(
        const Vec3& a,
        const EShape& sa,
        const Vec3& b,
        const EShape& sb)
    {
        float radius = sa.m_radius + sb.m_radius;

        return DistanceSq(a, b) <= radius * radius;
    }

    // -------------------------------------------------
    // Sphere - Capsule
    // -------------------------------------------------

    static bool SphereCapsule(
        const Vec3& spherePos,
        const EShape& sphere,
        const Vec3& capsulePos,
        const EShape& capsule)
    {
        Vec3 start, end;

        GetCapsuleSegment(
            capsulePos,
            capsule,
            start,
            end
        );

        Vec3 closest = ClosestPointSegment(
            spherePos,
            start,
            end
        );

        float radius = sphere.m_radius + capsule.m_radius;

        return DistanceSq(spherePos, closest)
            <= radius * radius;
    }

    // -------------------------------------------------
    // Segment - Segment Distance
    // -------------------------------------------------

    static float SegmentSegmentDistanceSq(
        const Vec3& p1,
        const Vec3& q1,
        const Vec3& p2,
        const Vec3& q2)
    {
        constexpr float EPSILON = 1e-8f;

        Vec3 d1 = Sub(q1, p1);
        Vec3 d2 = Sub(q2, p2);
        Vec3 r = Sub(p1, p2);

        float a = Dot(d1, d1);
        float e = Dot(d2, d2);
        float f = Dot(d2, r);

        float s = 0.0f;
        float t = 0.0f;

        if (a <= EPSILON && e <= EPSILON)
            return DistanceSq(p1, p2);

        if (a <= EPSILON)
        {
            t = std::clamp(f / e, 0.0f, 1.0f);
        }
        else
        {
            float c = Dot(d1, r);

            if (e <= EPSILON)
            {
                s = std::clamp(-c / a, 0.0f, 1.0f);
            }
            else
            {
                float b = Dot(d1, d2);
                float denom = a * e - b * b;

                if (denom > EPSILON)
                {
                    s = std::clamp(
                        (b * f - c * e) / denom,
                        0.0f,
                        1.0f
                    );
                }

                t = (b * s + f) / e;

                if (t < 0.0f)
                {
                    t = 0.0f;
                    s = std::clamp(-c / a, 0.0f, 1.0f);
                }
                else if (t > 1.0f)
                {
                    t = 1.0f;
                    s = std::clamp(
                        (b - c) / a,
                        0.0f,
                        1.0f
                    );
                }
            }
        }

        Vec3 c1 = Add(p1, Mul(d1, s));
        Vec3 c2 = Add(p2, Mul(d2, t));

        return DistanceSq(c1, c2);
    }

    // -------------------------------------------------
    // Capsule - Capsule
    // -------------------------------------------------

    static bool CapsuleCapsule(
        const Vec3& a,
        const EShape& sa,
        const Vec3& b,
        const EShape& sb)
    {
        Vec3 aStart, aEnd;
        Vec3 bStart, bEnd;

        GetCapsuleSegment(a, sa, aStart, aEnd);
        GetCapsuleSegment(b, sb, bStart, bEnd);

        float radius = sa.m_radius + sb.m_radius;

        return SegmentSegmentDistanceSq(
            aStart,
            aEnd,
            bStart,
            bEnd
        ) <= radius * radius;
    }

    // -------------------------------------------------
    // Point - AABB Distance
    // -------------------------------------------------

    static float PointAABBDistanceSq(
        const Vec3& point,
        const Vec3& center,
        const Vec3& halfExtents)
    {
        Vec3 closest = ClosestPointAABB(
            point,
            center,
            halfExtents
        );

        return DistanceSq(point, closest);
    }

    // -------------------------------------------------
    // Cube - Capsule
    // -------------------------------------------------

    static bool CubeCapsule(
        const Vec3& cubePos,
        const EShape& cube,
        const Vec3& capsulePos,
        const EShape& capsule)
    {
        Vec3 start, end;

        GetCapsuleSegment(
            capsulePos,
            capsule,
            start,
            end
        );

        // Minimize distance between segment and AABB.
        // The squared distance function along a segment
        // is convex, so ternary search can find its minimum.

        Vec3 direction = Sub(end, start);

        float left = 0.0f;
        float right = 1.0f;

        for (int i = 0; i < 48; ++i)
        {
            float t1 = (2.0f * left + right) / 3.0f;
            float t2 = (left + 2.0f * right) / 3.0f;

            Vec3 p1 = Add(start, Mul(direction, t1));
            Vec3 p2 = Add(start, Mul(direction, t2));

            float d1 = PointAABBDistanceSq(
                p1,
                cubePos,
                cube.m_halfExtents
            );

            float d2 = PointAABBDistanceSq(
                p2,
                cubePos,
                cube.m_halfExtents
            );

            if (d1 < d2)
                right = t2;
            else
                left = t1;
        }

        float t = (left + right) * 0.5f;

        Vec3 closest = Add(
            start,
            Mul(direction, t)
        );

        float distanceSq = PointAABBDistanceSq(
            closest,
            cubePos,
            cube.m_halfExtents
        );

        return distanceSq <=
            capsule.m_radius * capsule.m_radius;
    }
};
