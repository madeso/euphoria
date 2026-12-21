#pragma once

#include "eu/core/key.h"
#include "eu/core/sensitivity.h"

namespace eu::core
{
    struct FpsController
    {
        An rotation_angle;
        An look_angle;
        bool is_left_down = false;
        bool is_right_down = false;
        bool is_forward_down = false;
        bool is_backward_down = false;
        bool is_up_down = false;
        bool is_down_down = false;
        v3 position;
        float move_speed = 3.0f;
        Sensitivity look_sensitivity;

        FpsController();

        void look(float delta_rot, float delta_look);
        void move_left(bool down);
        void move_right(bool down);
        void move_forward(bool down);
        void move_backward(bool down);
        void move_up(bool down);
        void move_down(bool down);
        void on_key(Key key, bool down);
        void update(float delta);
        void look_in_direction(const n3& v);

        [[nodiscard]] Q get_rotation() const;

        static Q calc_rotation
            (const An& rotation_angle, const An& look_angle);
    };

}

