#include "eu/core/mesh.h"

namespace
{
    namespace internal
    {
        using namespace eu;
        using namespace eu::core;

        Aabb
        calc_aabb(const Geom& geom, const m4& tr)
        {
            Aabb aabb = Aabb::create_empty();

            for (const auto& p : geom.vertices)
            {
                aabb.extend(tr.get_transformed_point(p.position));
            }

            return aabb;
        }

        Aabb
        calc_aabb(const TransformedGeom& geom)
        {
            Aabb aabb = Aabb::create_empty();

            for (const auto& part : geom.geoms)
            {
                aabb.extend(calc_aabb(part.geom, geom.transform));
            }

            return aabb;
        }
    }
}

namespace eu::core
{
    Aabb calc_aabb(const Mesh& mesh)
    {
        Aabb aabb = Aabb::create_empty();

        for (const auto& part : mesh.geoms)
        {
            aabb.extend(internal::calc_aabb(part));
        }

        return aabb;
    }
}
