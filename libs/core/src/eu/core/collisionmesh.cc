#include <algorithm>

#include "eu/core/collisionmesh.h"
#include "eu/core/plane.h"
#include "eu/core/mesh.h"
#include "eu/core/intersection.h"


namespace eu::core
{


void
CollisionMesh::add(const Mesh& mesh)
{
    for (const auto& geom : mesh.geoms)
    {
        for (const auto& mg : geom.geoms)
        {
            const auto& part = mg.geom;
            const auto point_base = static_cast<u32>(points.size());

            points.reserve(points.size() + part.vertices.size());
            for (const auto& p : part.vertices)
            {
                points.emplace_back(p.position);
            }

            faces.reserve(faces.size() + part.faces.size());
            for (const auto& f : part.faces)
            {
                faces.emplace_back
                (
                    point_base + f.a,
                    point_base + f.b,
                    point_base + f.c
                );
            }
        }
    }
}


std::optional<StartEndIntersection>
get_intersection
(
    const nr3& r,
    const Aabb& aabb
)
{
    // https://www.scratchapixel.com/lessons/3d-basic-rendering/minimal-ray-tracer-rendering-simple-shapes/ray-box-intersection

    // todo(Gustav): refactor aabb class?
    const v3 bounds[]{ aabb.min, aabb.max };

    // todo(Gustav): move to ray class?
    const v3 r_invdir = 1.0f / r.dir;
    const int r_sign[3] =
    {
        r_invdir.x < 0 ? 1 : 0,
        r_invdir.y < 0 ? 1 : 0,
        r_invdir.z < 0 ? 1 : 0
    };

    float tmin = (bounds[r_sign[0]].x - r.from.x) * r_invdir.x;
    float tmax = (bounds[1 - r_sign[0]].x - r.from.x) * r_invdir.x;
    const float tymin = (bounds[r_sign[1]].y - r.from.y) * r_invdir.y;
    const float tymax = (bounds[1 - r_sign[1]].y - r.from.y) * r_invdir.y;

    if ((tmin > tymax) || (tymin > tmax))
    {
        return std::nullopt;
    }
    tmin = std::max(tymin, tmin);
    tmax = std::min(tymax, tmax);

    const float tzmin = (bounds[r_sign[2]].z - r.from.z) * r_invdir.z;
    const float tzmax = (bounds[1 - r_sign[2]].z - r.from.z) * r_invdir.z;

    if ((tmin > tzmax) || (tzmin > tmax))
    {
        return std::nullopt;
    }

    tmin = std::max(tzmin, tmin);
    tmax = std::min(tzmax, tmax);

    return StartEndIntersection{.start = tmin, .end = tmax };
}


float get_intersection(const nr3& r, const Plane& p)
{
    return -(r.from.dot(p.normal) + p.distance) / r.dir.dot(p.normal);
}


std::optional<float>
get_intersection(const nr3& ray, const CollisionMesh& mesh)
{
    std::optional<float> closest_intersection = std::nullopt;

    for(const auto& face: mesh.faces)
    {
        const auto face_intersection =  get_intersection_ray_triangle
        (
            ray,
            mesh.points[face.x], mesh.points[face.y], mesh.points[face.z]
        );

        if(closest_intersection.has_value() && face_intersection.has_value())
        {
            if(*face_intersection < *closest_intersection)
            {
                closest_intersection = face_intersection;
            }
        }
        else if (closest_intersection.has_value() == false)
        {
            closest_intersection = face_intersection;
        }
    }

    return closest_intersection;
}


}
