#pragma once

#include <optional>

namespace eu::core
{
    std::optional<float>
    get_intersection_ray_triangle
    (
        const nr3& ray,
        const v3& v0, const v3& v1, const v3& v2
    );
}

