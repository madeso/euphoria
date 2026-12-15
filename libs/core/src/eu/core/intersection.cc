#include "eu/core/intersection.h"


namespace eu::core
{
    /**
     * This implements the Möller–Trumbore intersection algorithm.
     * https://en.wikipedia.org/wiki/M%C3%B6ller%E2%80%93Trumbore_intersection_algorithm
     */
    std::optional<float>
    get_intersection_ray_triangle
    (
        const nr3& ray,
        const v3& v0, const v3& v1, const v3& v2
    )
    {
        constexpr float epsilon = 0.0000001f;
        
        const auto edge1 = v1 - v0;
        const auto edge2 = v2 - v0;
        const auto h = ray.dir.cross(edge2);
        const auto a = edge1.dot(h);
        if (a > -epsilon && a < epsilon)
        {
            return std::nullopt;
        }
        
        const auto f = 1.0f/a;
        const auto s = ray.from - v0;
        const auto u = f * s.dot(h);
        if (u < 0.0f || u > 1.0f)
        {
            return std::nullopt;
        }
        
        const auto q = s.cross(edge1);
        const auto v = f * ray.dir.dot(q);
        if (v < 0.0f || u + v > 1.0f)
        {
            return std::nullopt;
        }
        
        const auto t = f * edge2.dot(q);
        if (t > epsilon)
        {
            return t;
        }
        else
        {
            return std::nullopt;
        }
    }
}
