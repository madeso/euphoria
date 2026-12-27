#include "eu/editor/tool_notool.h"

#include "eu/editor/icons.h"
#include "dear_imgui/imgui.h"

#include "eu/editor/editor.h"
#include "eu/editor/app.h"
#include "eu/editor/keyboardstate.h"
#include "eu/editor/tilelibrary.h"
#include "eu/imgui/ui.h"


namespace eu::editor
{
    ToolNoTool::ToolNoTool(App* a)
        : app(a)
    {
    }


    bool
    ToolNoTool::is_busy(Editor*)
    {
        return false;
    }


    void
    ToolNoTool::update(Editor*)
    {
    }


    void
    ToolNoTool::on_mouse(Editor* editor, core::MouseButton button, const KeyboardState& state, bool down)
    {
        if (down) { return; }
        if (button != core::MouseButton::left) { return; }

        const auto ray = core::from_mouse_to_unit_ray(editor->camera, editor->viewport, editor->mouse);
        if (ray.has_value() == false)
        {
            return;
        }

        active_selection_click.meshes = editor->raycast(*ray);
        active_selection_click.ctrl_down = state.ctrl;

        switch(active_selection_click.meshes.size())
        {
        case 0:
            if (active_selection_click.ctrl_down == false)
            {
                editor->set_all_selected(false);
            }
            break;
        case 1:
            if (active_selection_click.ctrl_down == false)
            {
                editor->set_all_selected(false);
            }
            {
                auto& m = active_selection_click.meshes[0];
                m->is_selected = !m->is_selected;
            }
            break;
        default:
            trigger_selection_popup = true;
        }
    }


    void
    ToolNoTool::on_key(Editor*, core::Key, bool)
    {
    }


    void
    ToolNoTool::on_scroll(Editor*, const v2&)
    {
    }


    void
    ToolNoTool::on_editor(Editor* editor)
    {
        ImGui::Text("<No tool>");

        if
        (
            ImGui::Button
            (
                global_space
                ? ICONS_GLOBAL_SPACE " global"
                : ICONS_LOCAL_SPACE " local"
            )
        )
        {
            global_space = !global_space;
        }
        app->show_help("Toggle the global/local space");

        if (imgui::toggle(icons::translate_tool, is_translate == true))
        {
            is_translate = true;
        }
        ImGui::SameLine();
        if (imgui::toggle(icons::rotate_tool, is_translate == false))
        {
            is_translate = false;
        }

        if (is_translate)
        {
            imgui::toggle("X", &translate_x);
            ImGui::SameLine();
            imgui::toggle("Y", &translate_y);
            ImGui::SameLine();
            imgui::toggle("Z", &translate_z);
        }
        else
        {
            imgui::toggle("X", &rotate_x);
            ImGui::SameLine();
            imgui::toggle("Y", &rotate_y);
            ImGui::SameLine();
            imgui::toggle("Z", &rotate_z);
        }

        app->guizmo
        (
            is_translate,
            global_space,
            translate_x, translate_y, translate_z,
            rotate_x, rotate_y, rotate_z
        );

        if(trigger_selection_popup)
        {
            trigger_selection_popup = false;
            ImGui::OpenPopup("popup");
        }

        if (ImGui::BeginPopup("popup"))
        {
            for(auto& m: active_selection_click.meshes)
            {
                if(active_selection_click.ctrl_down)
                {
                    ImGui::Checkbox(m->tile->name.c_str(), &m->is_selected);
                }
                else
                {
                    if( ImGui::Button(m->tile->name.c_str()) )
                    {
                        editor->set_all_selected(false);
                        m->is_selected = !m->is_selected;
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
            ImGui::EndPopup();
        }
    }
}
