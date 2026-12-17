#include "eu/editor/tilelibrary.h"

#include "eu/io/mesh.h"

#include "dear_imgui/imgui.h"

#include <filesystem>


namespace eu::editor
{
    Tile::Tile()
        : path("~/unknown_tile")
        , aabb(Aabb::create_empty())
    {
    }


    Tile::~Tile() = default;


    TileLibrary::TileLibrary(io::FileSystem* fs)
        : file_system(fs)
    {
    }


    std::shared_ptr<Tile>
    TileLibrary::get_first_tile()
    {
        if(tiles.empty())
        {
            return nullptr;
        }
        else
        {
            return tiles[0];
        }
    }


    bool
    TileLibrary::run_imgui_list(std::shared_ptr<Tile>* selected_tile)
    {
        if(tiles.empty()) { return false; }

        bool tile_has_changed = false;

        ImGui::BeginListBox("Tiles");
        for(auto& tile: tiles)
        {
            std::string display = fmt::format("{}: {}", tile->name, tile->aabb.get_size());
            if(ImGui::Selectable(display.c_str(), (*selected_tile)->mesh == tile->mesh))
            {
                *selected_tile = tile;
                tile_has_changed = true;
            }
        }
        ImGui::EndListBox();

        return tile_has_changed;
    }


    void
    TileLibrary::add_file
    (
        const std::string& path,
        const core::CompiledGeomVertexAttributes& layout, const render::Renderer* shader_resource, render::TextureCache* texture_cache
    )
    {
        const auto mesh = eu::io::mesh_from_file(path);

        auto tile = std::make_shared<editor::Tile>();
        tile->path = path;
        tile->name = std::filesystem::path{ path }.stem().string();
        tile->aabb = calc_aabb(mesh);
        tile->collison.add(mesh);
        tile->mesh = std::make_shared<render::CompiledMesh>(
            eu::render::compile_mesh(USE_DEBUG_LABEL_MANY(path) mesh, layout, shader_resource, texture_cache));
        tiles.push_back(tile);
    }

}
