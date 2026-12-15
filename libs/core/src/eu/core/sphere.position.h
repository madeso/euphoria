#pragma once


namespace eu::core
{
    struct Sphere
    {
        float radius;
    };
    struct SphereAndPosition
    {
        Sphere sphere;
        v3 center;
    };

    SphereAndPosition
    build_bounding_sphere(const std::vector<v3>& positions);
}

