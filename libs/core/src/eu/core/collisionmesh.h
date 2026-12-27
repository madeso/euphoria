#pragma once


#include <optional>


namespace eu::core
{
struct Plane;
struct Mesh;

struct CollisionFace
{
    u32 x;
    u32 y;
    u32 z;

    constexpr CollisionFace(int xx, int yy, int zz)
        : x(xx), y(yy), z(zz) {}
};

struct CollisionMesh
{
    std::vector<v3> points;
    std::vector<CollisionFace> faces;

    void add(const Mesh& mesh);
};


struct StartEndIntersection
{
    float start;
    float end;
};

std::optional<StartEndIntersection> get_intersection(const nr3& r, const Aabb& aabb);

std::optional<float> get_intersection(const nr3& ray, const CollisionMesh& mesh);

float get_intersection(const nr3& r, const Plane& p);


}
