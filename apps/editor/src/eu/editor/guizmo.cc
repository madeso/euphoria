#include "eu/editor/guizmo.h"

#include "dear_imgui/imgui.h"
#include "src/ImGuizmo.h"


namespace eu::editor::guizmo
{
    void setup()
    {
        ImGuizmo::SetDrawlist(ImGui::GetForegroundDrawList());
    }


    void begin()
    {
        ImGuizmo::BeginFrame();
    }

    namespace
    {
        std::optional<ImGuizmo::OPERATION>
        combine
        (
            bool a, ImGuizmo::OPERATION ao,
            bool b, ImGuizmo::OPERATION bo,
            bool c, ImGuizmo::OPERATION co
        )
        {
            // todo(Gustav): add a none value to ImGuizmo so we can remove the static cast
            constexpr const auto none = static_cast<ImGuizmo::OPERATION>(0);

            auto r = none;

            if(a) { r = r | ao; }
            if(b) { r = r | bo; }
            if(c) { r = r | co; }

            if (r != none)
            {
                return r;
            }
            else
            {
                return std::nullopt;
            }
        }
    }


    bool
    translate
    (
        bool is_local,
        const std::optional<v3>& snap,
        const m4& camera_view,
        const m4& camera_projection,
        const m4& model,
        bool tx, bool ty, bool tz,
        v3* new_position
    )
    {
        const auto current_gizmo_mode = is_local ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

        const auto operation = combine
        (
            tx, ImGuizmo::TRANSLATE_X,
            ty, ImGuizmo::TRANSLATE_Y,
            tz, ImGuizmo::TRANSLATE_Z
        );

        if (operation.has_value() == false)
        {
            return false;
        }

        {
            ImGuiIO& io = ImGui::GetIO();
            ImGuizmo::SetRect(0, 0, io.DisplaySize.x, io.DisplaySize.y);
        }

        auto model_to_modify = model;

        const auto was_modified = ImGuizmo::Manipulate
        (
            camera_view.get_column_major_data_ptr(),
            camera_projection.get_column_major_data_ptr(),
            *operation,
            current_gizmo_mode,
            model_to_modify.get_column_major_data_ptr(),
            nullptr,
            snap.has_value() ? &snap->x : nullptr
        );

        if (was_modified)
        {
            float matrix_rotation[3];
            float matrix_scale[3];

            ImGuizmo::DecomposeMatrixToComponents
            (
                model_to_modify.get_column_major_data_ptr(),
                new_position->get_data_ptr(), matrix_rotation, matrix_scale
            );
        }

        return was_modified;
    }


    bool
    rotate
    (
        bool is_local,
        const std::optional<An>& snap,
        const m4& camera_view,
        const m4& camera_projection,
        const m4& model,
        bool rx, bool ry, bool rz,
        Q* new_rotation
    )
    {
        const auto current_gizmo_mode = is_local ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

        const auto operation = combine
        (
            rx, ImGuizmo::ROTATE_X,
            ry, ImGuizmo::ROTATE_Y,
            rz, ImGuizmo::ROTATE_Z
        );

        if (operation.has_value() == false)
        {
            return false;
        }

        {
            ImGuiIO& io = ImGui::GetIO();
            ImGuizmo::SetRect(0, 0, io.DisplaySize.x, io.DisplaySize.y);
        }

        auto model_to_modify = model;

        const auto snap_degrees = snap.value_or(no_rotation).as_degrees();

        const auto was_modified = ImGuizmo::Manipulate
        (
            camera_view.get_column_major_data_ptr(),
            camera_projection.get_column_major_data_ptr(),
            *operation,
            current_gizmo_mode,
            model_to_modify.get_column_major_data_ptr(),
            nullptr,
            snap.has_value() ? &snap_degrees : nullptr
        );

        if (was_modified)
        {
            float matrix_position[3];
            float matrix_rotation[3];
            float matrix_scale[3];

            ImGuizmo::DecomposeMatrixToComponents
            (
                model_to_modify.get_column_major_data_ptr(),
                matrix_position, matrix_rotation, matrix_scale
            );

            *new_rotation = Q::From
            (
                Ypr
                {
                    .yaw=An::from_degrees(matrix_rotation[2]),
                    .pitch=An::from_degrees(matrix_rotation[1]),
                    .roll=An::from_degrees(matrix_rotation[0])
                }
            );
        }

        return was_modified;
    }
}
