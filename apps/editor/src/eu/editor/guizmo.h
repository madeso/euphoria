#pragma once

#include <optional>


namespace eu::editor::guizmo
{
    void setup();
    void begin();

    bool
    translate
    (
        bool is_local,
        const std::optional<v3>& snap,
        const m4& camera_view,
        const m4& camera_projection,
        const m4& model,
        bool x, bool y, bool z,
        v3* new_position
    );

    bool
    rotate
    (
        bool is_local,
        const std::optional<An>& snap,
        const m4& camera_view,
        const m4& camera_projection,
        const m4& model,
        bool y, bool p, bool r,
        Q* new_rotation
    );
}
