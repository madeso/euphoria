#pragma once

#include <optional>

#include "eu/core/key.h"
#include "eu/core/camera.h"
#include "eu/core/layer.h"
#include "eu/core/sphere.position.h"

#include "eu/editor/toolstack.h"


namespace eu::render
{
    struct World;
    struct MeshInstance;
}


namespace eu::editor
{
    struct Tile;
    struct TileLibrary;
    struct Grid;
    struct KeyboardState;


    struct PlacedMesh
    {
        std::shared_ptr<render::MeshInstance> actor;
        std::shared_ptr<editor::Tile> tile;
        bool is_selected = false;
    };


    // todo(Gustav): Should editor and T3d structs be merged?
    struct Editor
    {
        editor::Grid* grid;
        render::World* world;
        editor::TileLibrary* tile_library;
        core::CompiledCamera camera;
        core::Layer viewport;

        v2 mouse;
        ToolStack tools;

        std::vector<std::shared_ptr<PlacedMesh>> placed_meshes;
        std::shared_ptr<Tile> selected_tile;

        // todo(Gustav): move camera here so we can have camera movement
        // change so that fps control rotate focus point around current camera pos


        Editor(editor::Grid* agrid, render::World* aworld, editor::TileLibrary* atile_library);


        std::shared_ptr<PlacedMesh>
        get_first_selected_or_null();


        void
        set_all_selected(bool is_selected);


        [[nodiscard]] std::optional<core::SphereAndPosition>
        calculate_selected_bounding_sphere() const;


        std::vector<std::shared_ptr<PlacedMesh>>
        raycast(const nr3& ray);

        std::optional<v3>
        raycast_closest_point(const nr3& ray);


        // current tool callbacks
        bool
        is_busy();


        void
        update();


        void
        on_mouse(core::MouseButton button, const KeyboardState& state, bool down);


        void
        on_key(core::Key key, bool down);


        void
        on_scroll(const v2& scroll);


        void
        on_editor();


        [[nodiscard]] std::vector<int>
        get_selected_indices() const;


        void
        run_tools
        (
            bool is_translate, bool global_space, const core::CompiledCamera& cc,
            bool translate_x, bool translate_y, bool translate_z,
            bool rotate_x, bool rotate_y, bool rotate_z
        );
    };
}
