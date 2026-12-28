#include "eu/editor/editor.h"


#include "eu/core/intersection.h"
// #include "eu/core/sphere.builder.h"
#include "eu/render/world.h"
#include "eu/editor/guizmo.h"

#include "eu/editor/tool.h"
#include "eu/editor/tilelibrary.h"
#include "eu/editor/grid.h"


namespace eu::editor
{
    Editor::Editor
    (
        editor::Grid* agrid,
        render::World* aworld,
        editor::TileLibrary* atile_library
    )
        : grid(agrid)
        , world(aworld)
        , tile_library(atile_library)
        , camera(m4_identity, m4_identity, m4_identity, m4_identity, {0,0,0}, kk::in)
        , viewport(Rect::From_Size({ 10, 10 }))
        , mouse(0, 0)
    {
    }


    std::shared_ptr<PlacedMesh>
    Editor::get_first_selected_or_null()
    {
        for (auto mesh : placed_meshes)
        {
            if (mesh->is_selected)
            {
                return mesh;
            }
        }

        return nullptr;
    }


    void
    Editor::set_all_selected(bool is_selected)
    {
        for (auto mesh : placed_meshes)
        {
            mesh->is_selected = is_selected;
        }
    }

    [[nodiscard]] std::optional<core::SphereAndPosition>
    Editor::calculate_selected_bounding_sphere() const
    {
        std::vector<v3> points;

        for (auto mesh : placed_meshes)
        {
            if(mesh->is_selected)
            {
                const auto mm = mesh->actor->transform;
                const auto corners = mesh->tile->aabb.calc_all_corners();
                for(const auto& c: corners)
                {
                    points.emplace_back(mm.get_transformed_point(c));
                }
            }
        }

        if(points.empty()) { return std::nullopt; }
        else { return core::build_bounding_sphere(points);}
    }


    std::vector<std::shared_ptr<PlacedMesh>>
    Editor::raycast(const nr3& ray)
    {
        std::vector<std::shared_ptr<PlacedMesh>> r;

        for (auto mesh : placed_meshes)
        {
            const auto transformed_ray = ray.get_transform(mesh->actor->transform.get_inverted());
            const auto collision = core::get_intersection(transformed_ray, mesh->tile->aabb).has_value();

            if (collision)
            {
                const auto mesh_collision = core::get_intersection(transformed_ray, mesh->tile->collison).has_value();

                if(mesh_collision)
                {
                    r.emplace_back(mesh);
                }
            }
        }

        return r;
    }


    std::optional<v3>
    Editor::raycast_closest_point(const nr3& ray)
    {
        std::optional<v3> r;

        for (auto mesh : placed_meshes)
        {
            const auto transformed_ray = ray.get_transform(mesh->actor->transform.get_inverted());
            const auto collision = core::get_intersection(transformed_ray, mesh->tile->aabb).has_value();

            if (collision)
            {
                const auto mesh_collision = core::get_intersection(transformed_ray, mesh->tile->collison);

                // todo(Gustav): discard this collision if all the aabb are further away than the current distance
                if(mesh_collision)
                {
                    const auto this_point = transformed_ray.get_point(*mesh_collision);
                    if(r)
                    {
                        if
                        (
                            v3::From_To(ray.from, *r).get_length_squared() >
                            v3::From_To(ray.from, this_point).get_length_squared()
                        )
                        {
                            r = this_point;
                        }
                    }
                    else
                    {
                        r = this_point;
                    }
                }
            }
        }

        return r;
    }


    // current tool callbacks
    bool
    Editor::is_busy()
    {
        return tools.get_current_tool()->is_busy(this);
    }


    void
    Editor::update()
    {
        tools.get_current_tool()->update(this);
    }


    void
    Editor::on_mouse(core::MouseButton button, const KeyboardState& state, bool down)
    {
        tools.get_current_tool()->on_mouse(this, button, state, down);
    }


    void
    Editor::on_key(core::Key key, bool down)
    {
        tools.get_current_tool()->on_key(this, key, down);
    }


    void
     Editor::on_scroll(const v2& scroll)
    {
        tools.get_current_tool()->on_scroll(this, scroll);
    }


    void
    Editor::on_editor()
    {
        tools.get_current_tool()->on_editor(this);
    }


    std::vector<int>
    Editor::get_selected_indices() const
    {
        std::vector<int> selections;

        int index = 0;
        for (auto mesh : placed_meshes)
        {
            if (mesh->is_selected)
            {
                selections.emplace_back(index);
            }

            index += 1;
        }

        return selections;
    }


    namespace
    {
        std::optional<v3>
        get_position_snap(const Grid& grid)
        {
            if (grid.snap_enabled)
            {
                return v3{ grid.small_step, grid.small_step , grid.small_step };
            }
            else
            {
                return std::nullopt;
            }
        }


        std::optional<An>
        get_angle_snap(const Grid& grid)
        {
            if (grid.snap_enabled)
            {
                return grid.angle_snap;
            }
            else
            {
                return std::nullopt;
            }
        }


        void
        run_single_selection
        (
            const Grid& grid, std::shared_ptr<PlacedMesh> mesh,
            bool is_translate, bool global_space, const core::CompiledCamera& cc,
            bool translate_x, bool translate_y, bool translate_z,
            bool rotate_x, bool rotate_y, bool rotate_z
        )
        {
            if (is_translate)
            {
                auto transform = transform_from_matrix(mesh->actor->transform);
                const auto moved = guizmo::translate
                (
                    !global_space,
                    get_position_snap(grid),
                    cc.view_from_world,
                    cc.clip_from_view,
                    mesh->actor->transform,
                    translate_x, translate_y, translate_z,
                    &transform.position
                );
                if (moved)
                {
                    mesh->actor->transform = matrix_from_transform(transform);
                }
            }
            else
            {
                auto transform = transform_from_matrix(mesh->actor->transform);
                const auto rotated = guizmo::rotate
                (
                    !global_space,
                    get_angle_snap(grid),
                    cc.view_from_world,
                    cc.clip_from_view,
                    mesh->actor->transform,
                    rotate_x, rotate_y, rotate_z,
                    &transform.rotation
                );
                if (rotated)
                {
                    mesh->actor->transform = matrix_from_transform(transform);
                }
            }
        }


        v3
        get_common_position
        (
            const std::vector<std::shared_ptr<PlacedMesh>>& meshes,
            const std::vector<int>& selections
        )
        {
            ASSERT(selections.empty() == false);

            auto p = v3{ 0.0f, 0.0f, 0.0f };
            int count = 0;

            for (auto selection : selections)
            {
                p += meshes[selection]->actor->transform.get_translation();
                count += 1;
            }

            return p / static_cast<float>(count);
        }


        Q
        get_common_rotation
        (
            const std::vector<std::shared_ptr<PlacedMesh>>& meshes,
            const std::vector<int>& selections
        )
        {
            ASSERT(selections.empty() == false);

            // todo(Gutav): is this the correct way?
            // should we calculate the average rotation instead of just grabbing one?
            return transform_from_matrix(meshes[selections[0]]->actor->transform).rotation;
        }


        v3
        snap_or_not
        (
            std::optional<v3> snap,
            const v3& point
        )
        {
            if (snap.has_value())
            {
                return v3
                {
                    snap_to(point.x, snap->x),
                    snap_to(point.y, snap->y),
                    snap_to(point.z, snap->z)
                };
            }
            else
            {
                return point;
            }
        }


        void
        run_multi_selection_translate
        (
            const Grid& grid,
            std::vector<std::shared_ptr<PlacedMesh>>* meshes_ptr, const std::vector<int>& selections,
            bool global_space, const core::CompiledCamera& cc,
            bool translate_x, bool translate_y, bool translate_z
        )
        {
            auto& meshes = *meshes_ptr;
            const auto original_base_position = get_common_position(meshes, selections);
            const auto original_position = snap_or_not(get_position_snap(grid), original_base_position);
            const auto rotation = get_common_rotation(meshes, selections);

            auto position = original_position;

            const auto has_been_translated = guizmo::translate
            (
                !global_space,
                get_position_snap(grid),
                cc.view_from_world,
                cc.clip_from_view,
                matrix_from_transform(Transform{.position = position, .rotation = rotation, .scale = {1, 1, 1}}),
                translate_x, translate_y, translate_z,
                &position
            );

            if (has_been_translated)
            {
                const auto translation = v3::From_To(original_position, position);

                for (auto selection : selections)
                {
                    auto& act = meshes[selection]->actor;
                    act->transform.set_translation(act->transform.get_translation() + translation);
                }
            }
        }

        void
        run_multi_selection_rotate
        (
            const Grid& grid,
            std::vector<std::shared_ptr<PlacedMesh>>* meshes_ptr, const std::vector<int>& selections,
            bool global_space, const core::CompiledCamera& cc,
            bool rotate_x, bool rotate_y, bool rotate_z
        )
        {
            auto& meshes = *meshes_ptr;
            const auto position = get_common_position(meshes, selections);
            const auto original_rotation = get_common_rotation(meshes, selections);

            auto rotation = original_rotation;

            const auto has_been_rotated = guizmo::rotate
            (
                !global_space,
                get_angle_snap(grid),
                cc.view_from_world,
                cc.clip_from_view,
                matrix_from_transform(Transform{ .position = position, .rotation = rotation, .scale = {1, 1, 1} }),
                rotate_x, rotate_y, rotate_z,
                &rotation
            );

            if (has_been_rotated)
            {
                const auto change = Q::From_To(original_rotation, rotation).get_normalized();
                const auto delta =
                    matrix_from_transform(Transform{ .position = position, .rotation = change, .scale = {1, 1, 1} })
                    * m4::From_Translation(-position);

                for (auto selection : selections)
                {
                    auto act = meshes[selection]->actor;
                    act->transform = delta * act->transform;
                }
            }
        }

        void
        run_multi_selection
        (
            const Grid& grid,
            std::vector<std::shared_ptr<PlacedMesh>>* meshes_ptr, const std::vector<int>& selections,
            bool is_translate, bool global_space, const core::CompiledCamera& cc,
            bool translate_x, bool translate_y, bool translate_z,
            bool rotate_x, bool rotate_y, bool rotate_z
        )
        {
            if (is_translate)
            {
                run_multi_selection_translate
                (
                    grid,
                    meshes_ptr, selections,
                    global_space, cc,
                    translate_x, translate_y, translate_z
                );
            }
            else
            {
                run_multi_selection_rotate
                (
                    grid,
                    meshes_ptr, selections,
                    global_space, cc,
                    rotate_x, rotate_y, rotate_z
                );
            }
        }
    }


    void
    Editor::run_tools
    (
        bool is_translate, bool global_space, const core::CompiledCamera& cc,
        bool translate_x, bool translate_y, bool translate_z,
        bool rotate_x, bool rotate_y, bool rotate_z
    )
    {
        const auto selections = get_selected_indices();
        if (selections.empty()) { return; }

        if (selections.size() == 1)
        {
            auto mesh = placed_meshes[selections[0]];
            run_single_selection
            (
                *grid, placed_meshes[selections[0]],
                is_translate, global_space, cc,
                translate_x, translate_y, translate_z,
                rotate_x, rotate_y, rotate_z
            );
        }
        else
        {
            run_multi_selection
            (
                *grid, &placed_meshes, selections,
                is_translate, global_space, cc,
                translate_x, translate_y, translate_z,
                rotate_x, rotate_y, rotate_z
            );
        }
    }
}
