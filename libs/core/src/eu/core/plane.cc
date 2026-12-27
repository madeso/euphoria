#include "eu/core/plane.h"

namespace eu::core
{
    Plane::Plane(const n3& n, float d)
        : normal(n)
        , distance(d)
    {}


    Plane
    Plane::From_Normal_And_Point(const n3& normal, const v3& point)
    {
        return {normal, -normal.dot(point)};
    }
    

    std::optional<Plane>
    Plane::From_Points(const v3& p0, const v3& p1, const v3& p2)
    {
        const auto n = (p1 - p0).cross(p2 - p0).get_normalized();
        if (n.has_value() == false)
        {
            return std::nullopt;
        }

        return From_Normal_And_Point(*n, p0);
    }
}
