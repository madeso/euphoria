#pragma once

#include "eu/core/geom.h"


namespace eu::core
{

struct MeshGeom
{
    Geom geom;
    std::size_t material;
};

struct TransformedGeom
{
    std::string name;
    m4 transform = m4_identity;
    std::vector<MeshGeom> geoms;
};

struct Material
{
    bool unlit;

    Rgb color = colors::white;
    float alpha = 1.0f;

    // ignored if unlit = true
    Rgb ambient_tint = colors::white;
    Rgb specular_color = colors::white;
    float shininess = 32.0f;
    float emissive_factor = 0.0f;

    // unlit uses diffuse, ignores everything else
    std::optional<std::string> diffuse;
    std::optional<std::string> specular;
    std::optional<std::string> emissive;
};

struct Mesh
{
    // todo(Gustav): change the single list to a hierarchy?
    std::vector<TransformedGeom> geoms;
    std::vector<Material> materials;
};

Aabb calc_aabb(const Mesh& mesh);

}
