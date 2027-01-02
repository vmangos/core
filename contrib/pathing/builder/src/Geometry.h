/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

// Vectors, planes, boxes and placements.
//
// Two builds have to give the same bytes, and floats round after every step. Adding two numbers gives
// the same in either order, so of a sum of three products only the one that is added last makes a difference. That is
// why the products below take it as a template argument: Dot<Y> is (x + z) + y. Which one a place needs was found by
// comparing files and has no deeper reason. Do not "simplify" these, and do not build with contraction or fast math.
#ifndef PATHING_GEOMETRY_H
#define PATHING_GEOMETRY_H

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>

namespace Pathing
{
    enum Axis { X, Y, Z };

    struct Vec3
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;

        Vec3() = default;
        Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) { }

        float& operator[](int axis) { return axis == X ? x : axis == Y ? y : z; }
        float operator[](int axis) const { return axis == X ? x : axis == Y ? y : z; }
        Vec3& operator+=(Vec3 const& v) { x += v.x; y += v.y; z += v.z; return *this; }
    };

    inline Vec3 operator+(Vec3 const& a, Vec3 const& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
    inline Vec3 operator-(Vec3 const& a, Vec3 const& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
    inline Vec3 operator-(Vec3 const& v) { return { -v.x, -v.y, -v.z }; }
    inline Vec3 operator*(Vec3 const& v, float s) { return { v.x * s, v.y * s, v.z * s }; }
    inline bool operator==(Vec3 const& a, Vec3 const& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

    template <Axis Last>
    float Dot(Vec3 const& a, Vec3 const& b)
    {
        float const x = a.x * b.x, y = a.y * b.y, z = a.z * b.z;
        if (Last == X)
            return y + z + x;
        else if (Last == Y)
            return x + z + y;
        else
            return x + y + z;
    }

    template <Axis Last>
    float Length(Vec3 const& v) { return std::sqrt(Dot<Last>(v, v)); }

    inline float Distance(Vec3 const& a, Vec3 const& b) { return Length<Y>(a - b); }

    inline Vec3 Cross(Vec3 const& a, Vec3 const& b)
    {
        return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
    }

    // Twice the area of a triangle, along its normal
    inline Vec3 Cross(Vec3 const& a, Vec3 const& b, Vec3 const& c) { return Cross(b - a, c - a); }

    // Closer than the distance along each axis
    inline bool IsClose(Vec3 const& a, Vec3 const& b, float distance)
    {
        return std::fabs(a.x - b.x) < distance && std::fabs(a.y - b.y) < distance && std::fabs(a.z - b.z) < distance;
    }

    inline int Clamp(int value, int low, int high) { return std::min(std::max(value, low), high); }

    // The structs here with defaults need their constructors: Visual Studio 2015 makes no such struct out of { } without one.

    // normal . p + offset is how far p is in front
    struct Plane
    {
        Vec3 normal;
        float offset = 0.0f;

        Plane() = default;
        Plane(Vec3 const& normal_, float offset_) : normal(normal_), offset(offset_) { }

        float DistanceTo(Vec3 const& p) const { return Dot<Z>(normal, p) + offset; }
        float HeightAt(float x, float y) const { return -(normal.x * x + normal.y * y + offset) / normal.z; }
        // The same with another rounding. The files have some heights from this one.
        float LevelAt(Vec3 const& p) const { return -(Dot<Y>(normal, { p.x, p.y, 0.0f }) + offset) * (1.0f / normal.z); }
        // 1 for walls that look the same way, -1 for those that look at each other
        float LooksLike(Plane const& wall) const { return Dot<Y>(normal, { wall.normal.x, wall.normal.y, 0.0f }); }
        Plane Reversed() const { return { -normal, -offset }; }
        bool IsValid() const { return normal.x != 0.0f || normal.y != 0.0f || normal.z != 0.0f; }

        static Plane Through(Vec3 const& a, Vec3 const& b, Vec3 const& c);
    };

    // Where a line meets a plane, from the distances of its ends
    inline Vec3 Crossing(Vec3 const& a, float atA, Vec3 const& b, float atB)
    {
        float const share = atA / (atA - atB);
        return a + (b - a) * share;
    }

    struct Box
    {
        Vec3 low = { FLT_MAX, FLT_MAX, FLT_MAX };           // without anything in it
        Vec3 high = { -FLT_MAX, -FLT_MAX, -FLT_MAX };

        Box() = default;
        Box(Vec3 const& low_, Vec3 const& high_) : low(low_), high(high_) { }

        bool IsEmpty() const { return low.x > high.x; }
        Vec3 Middle() const { return (low + high) * 0.5f; }
        Vec3 Size() const { return high - low; }
        // With no end up or down
        Box Column() const { return { { low.x, low.y, -FLT_MAX }, { high.x, high.y, FLT_MAX } }; }

        void Add(Vec3 const& p)
        {
            for (int i = X; i <= Z; ++i)
            {
                low[i] = std::min(low[i], p[i]);
                high[i] = std::max(high[i], p[i]);
            }
        }

        void Add(Box const& box)
        {
            Add(box.low);
            Add(box.high);
        }

        Box Grown(float by) const { return { low - Vec3(by, by, by), high + Vec3(by, by, by) }; }

        bool OverlapsFlat(Box const& b) const { return low.x <= b.high.x && b.low.x <= high.x && low.y <= b.high.y && b.low.y <= high.y; }
        bool Overlaps(Box const& b) const { return OverlapsFlat(b) && low.z <= b.high.z && b.low.z <= high.z; }

        // Whether any of a line is inside or on a side
        bool IsMetBy(Vec3 const& from, Vec3 const& to) const;
    };

    template <class Points>
    Box BoxAround(Points const& points)
    {
        Box box;
        for (Vec3 const& p : points)
            box.Add(p);
        return box;
    }

    // Whether the line from + t * way meets a triangle, from either side. slack: widens the triangle by this
    // share
    inline bool MeetsTriangle(Vec3 const& from, Vec3 const& way, Vec3 const& a, Vec3 const& b, Vec3 const& c, float slack, float& t)
    {
        // Moeller, Trumbore: Fast, Minimum Storage Ray/Triangle Intersection
        double const parallel = 0.000001;                       // compared as a double
        Vec3 const ab = b - a;
        Vec3 const ac = c - a;
        Vec3 const p = Cross(way, ac);
        float const determinant = Dot<X>(ab, p);
        if (std::fabs(double(determinant)) < parallel)
            return false;

        float const inverse = 1.0f / determinant;
        Vec3 const s = from - a;
        float const u = Dot<X>(s, p) * inverse;
        if (u < -slack || u > slack + 1.0f)
            return false;
        Vec3 const q = Cross(s, ab);
        float const v = Dot<X>(way, q) * inverse;
        if (v < -slack || u + v > slack + 1.0f)
            return false;
        t = Dot<X>(ac, q) * inverse;
        return true;
    }

    // Where a model stands. The axes are the images of its own.
    class Placement
    {
        public:
            Placement() = default;
            // As an ADT has it: position (x, height, y), rotation in degrees
            Placement(Vec3 const& position, Vec3 const& rotation, float scale);

            Vec3 const& GetPosition() const { return m_origin; }

            // The same point three ways, see the top of the file: Last is for all but the height, LastHeight for that.
            template <Axis Last, Axis LastHeight>
            Vec3 ToWorld(Vec3 const& p) const
            {
                return { Dot<Last>(Column(X), p) + m_origin.x, Dot<Last>(Column(Y), p) + m_origin.y,
                         Dot<LastHeight>(Column(Z), p) + m_origin.z };
            }

            Box ToWorld(Box const& box) const;

            // Into the model: one for lines of sight, one for the rays that look for a roof
            Vec3 ToModelForView(Vec3 const& p) const
            {
                return { Dot<X>(m_back[X], p) + m_sightOrigin.x, Dot<Y>(m_back[Y], p) + m_sightOrigin.y,
                         Dot<X>(m_back[Z], p) + m_sightOrigin.z };
            }
            Vec3 ToModelForRoof(Vec3 const& p) const
            {
                return { Dot<Z>(m_back[X], p) + m_coverOrigin.x, Dot<Z>(m_back[Y], p) + m_coverOrigin.y,
                         Dot<Z>(m_back[Z], p) + m_coverOrigin.z };
            }
            // The direction against gravity, for the model
            Vec3 UpInModel() const { return { m_back[X].z, m_back[Y].z, m_back[Z].z }; }

            bool operator==(Placement const& other) const
            {
                return m_origin == other.m_origin && std::equal(m_axes, m_axes + 3, other.m_axes);
            }

        private:
            Vec3 Column(int i) const { return { m_axes[X][i], m_axes[Y][i], m_axes[Z][i] }; }

            Vec3 m_axes[3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
            Vec3 m_origin;
            Vec3 m_back[3];                                 // the axes, for the way back
            Vec3 m_sightOrigin;                             // the offset for ToModelFor..., one each
            Vec3 m_coverOrigin;
    };
}

#endif
