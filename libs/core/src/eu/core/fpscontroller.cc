#include "eu/core/fpscontroller.h"

namespace eu::core
{
    FpsController::FpsController()
        : rotation_angle(0.0_rad)
        , look_angle(0.0_rad)
        , position(zero3f)
        , look_sensitivity(0.10f)
    {}

    void
    FpsController::look(float x, float y)
    {
        rotation_angle += An::from_degrees(-x * look_sensitivity.get_multiplier_with_sign());
        look_angle += An::from_degrees(-y * look_sensitivity.get_multiplier_with_sign());

        rotation_angle.wrap();
    }

    void
    FpsController::move_left(bool down)
    {
        is_left_down = down;
    }
    void
    FpsController::move_right(bool down)
    {
        is_right_down = down;
    }
    void
    FpsController::move_forward(bool down)
    {
        is_forward_down = down;
    }
    void
    FpsController::move_backward(bool down)
    {
        is_backward_down = down;
    }
    void
    FpsController::move_up(bool down)
    {
        is_up_down = down;
    }
    void
    FpsController::move_down(bool down)
    {
        is_down_down = down;
    }

    void
    FpsController::on_key(Key key, bool down)
    {
        switch(key)
        {
        case Key::w:
        case Key::up: move_forward(down); return;
        case Key::s:
        case Key::down: move_backward(down); return;
        case Key::a:
        case Key::left: move_left(down); return;
        case Key::d:
        case Key::right: move_right(down); return;

        case Key::space: move_up(down); return;
        case Key::ctrl_left: move_down(down); return;
        default: return;
        }
    }

    void
    FpsController::update(float delta)
    {
        int forward = 0;
        int right = 0;
        int up = 0;

        if(is_forward_down)
        {
            forward += 1;
        }
        if(is_backward_down)
        {
            forward -= 1;
        }

        if(is_right_down)
        {
            right += 1;
        }
        if(is_left_down)
        {
            right -= 1;
        }

        if(is_up_down)
        {
            up += 1;
        }
        if(is_down_down)
        {
            up -= 1;
        }

        if(forward == 0 && right == 0 && up == 0)
        {
            return;
        }

        const auto input = get_rotation()
            .get_local_rui
            (
                static_cast<float>(right),
                static_cast<float>(up),
                static_cast<float>(forward)
            )
            .get_normalized().value_or({0,0,0})
            ;
        const auto movement = input * move_speed * delta;

        position += movement;
    }

    Q
    FpsController::calc_rotation(const An& rotation_angle, const An& look_angle)
    {
        const auto rotation = Q::From(rha(kk::y_axis, rotation_angle));
        const auto look = Q::From(rha(kk::x_axis, look_angle));
        return rotation * look;
    }

    Q
    FpsController::get_rotation() const
    {
        return calc_rotation(rotation_angle, look_angle);
    }


    void
    FpsController::look_in_direction(const n3& direction)
    {
        look_angle = asin(direction.y);
        rotation_angle = atan2(direction.x, direction.z) + An::from_degrees(180.0f);
    }

}
