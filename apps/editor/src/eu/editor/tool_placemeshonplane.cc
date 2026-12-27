#include <utility>

#include "eu/editor/tool_placemeshonplane.h"

#include "dear_imgui/imgui.h"

#include "eu/core/intersection.h"
// #include "eu/render/actor.h"

#include "eu/core/camera3.editor.h"
#include "eu/editor/editor.h"
#include "eu/editor/grid.h"
#include "eu/editor/tilelibrary.h"

namespace eu::editor
{
    ToolPlaceMeshOnAPlane::ToolPlaceMeshOnAPlane(std::shared_ptr<PlacedMesh> mesh_to_place)
        : placed_mesh(std::move(mesh_to_place))
        , plane(core::Plane::From_Normal_And_Point(kk::up, zero3f))
    {
    }


    bool
    ToolPlaceMeshOnAPlane::is_busy(Editor*)
    {
        return true;
    }

    void
    ToolPlaceMeshOnAPlane::update(Editor* editor)
    {
        auto ray = core::from_mouse_to_unit_ray(editor->camera, editor->viewport, editor->mouse);
        if (ray.has_value() == false)
        {
            return;
        }

        const auto t = core::get_intersection(*ray, plane);

        if(t < 0)
        {
            return;
        }

        // do intersection with plane...
        auto p = ray->get_point(t);

        if(editor->grid->snap_enabled)
        {
            p.x = snap_to(p.x, editor->grid->small_step);
            p.z = snap_to(p.z, editor->grid->small_step);
        }

        placed_mesh->actor->transform.set_translation(p);
    }


    void
    ToolPlaceMeshOnAPlane::on_mouse(Editor* editor, core::MouseButton button, const KeyboardState&, bool down)
    {
        if(down) { return; }

        switch(button)
        {
        case core::MouseButton::left:
            editor->tools.pop_tool();
            break;

        default:
            break;
        }
    }


    void
    ToolPlaceMeshOnAPlane::on_key(Editor* editor, core::Key key, bool down)
    {
        if(down) { return; }

        switch(key)
        {
        case core::Key::return_key:
            editor->tools.pop_tool();
            break;

        default:
            break;
        }
    }


    void
    ToolPlaceMeshOnAPlane::on_scroll(Editor*, const v2&)
    {
    }


    void
    ToolPlaceMeshOnAPlane::on_editor(Editor* editor)
    {
        ImGui::Text("Placing object in world!");


        if(editor->selected_tile != nullptr)
        {
            if(editor->tile_library->run_imgui_list(&editor->selected_tile))
            {
                placed_mesh->tile = editor->selected_tile;
                placed_mesh->actor->mesh = editor->selected_tile->mesh;
            }
        }
    }
}

