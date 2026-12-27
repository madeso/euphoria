#pragma once

#include "eu/core/collisionmesh.h"

#include "eu/render/world.h"

namespace eu::editor
{
    struct Tile
    {
        Tile();
        ~Tile();

        Tile(const Tile& other) = delete;
        void operator=(const Tile&) = delete;
        Tile(Tile&& other) = delete;
        void operator=(Tile&&) = delete;

        std::string path;
        Aabb aabb;  
        std::string name;

        core::CollisionMesh collison;
        std::shared_ptr<render::CompiledMesh> mesh;
    };


    struct TileLibrary
    {
        TileLibrary() = default;


        std::shared_ptr<Tile>
        get_first_tile();


        bool
        run_imgui_list(std::shared_ptr<Tile>* selected_tile);


        void
        add_file
        (
            const std::string& path,
            const core::CompiledGeomVertexAttributes& layout, const render::Renderer* shader_resource, render::TextureCache* texture_cache
        );


        std::vector<std::shared_ptr<Tile>> tiles;
    };

}
