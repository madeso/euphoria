#include "eu/core/sphere.position.h"

#include <algorithm>

namespace
{
    namespace internal
    {
        using namespace eu;
        v3
        calc_center(const std::vector<v3>& positions)
        {
            ASSERT(positions.empty() == false);

            auto center = zero3f;

            for (const auto& p : positions)
            {
                center += p;
            }

            return center / static_cast<float>(positions.size());
        }
    }
}

namespace eu::core
{
    SphereAndPosition
    build_bounding_sphere(const std::vector<v3>& positions)
    {
        ASSERT(positions.empty() == false);

        const auto center = internal::calc_center(positions);
        float radius_squared = 0;

        for (const auto& p : positions)
        {
            const auto length = v3::From_To(p, center).get_length_squared();
            radius_squared = std::max(length, radius_squared);
        }

        return
        {
            .sphere = Sphere{std::sqrt(radius_squared)},
            .center = center
        };
    }
}
