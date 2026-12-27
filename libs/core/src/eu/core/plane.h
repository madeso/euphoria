#pragma once

namespace eu::core
{
    struct Plane
    {
        n3 normal;
        float distance;

        Plane(const n3& n, float d);

        static Plane
        From_Normal_And_Point(const n3& normal, const v3& point);

        static std::optional<Plane>
        From_Points(const v3& p0, const v3& p1, const v3& p2);
    };
}
