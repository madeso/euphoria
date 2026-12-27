#include "eu/core/camera3.editor.h"

#include "eu/core/camera.h"
#include "eu/core/layer.h"
#include "eu/core/intersection.h"
//#include "eu/core/plane.h"
#include "eu/core/sphere.position.h"


/*
todo:
    tweak zoom factor:
        > reminder that you should use exponential interpolation, not lerp, for multiplicative quantities~
        > if you want to find the frequency, zoom level or scale, halfway between 2 and 8, then the right answer is 4, not 5
        > lerp( 2, 8, 0.5 ) = 5
        > eerp( 2, 8, 0.5 ) = 4
        https://mobile.twitter.com/FreyaHolmer/status/1486714301540831234?t=pA5lC-hN6l_AssTX-rxKbw&s=09
    2d camera
*/

namespace
{
    namespace detail
    {
        using namespace eu;
        using namespace eu::core;

        // unused
        // v3 from_world_to_clip(const CompiledCamera& cam, const v3& in_world)
        // {
        //     const v4 v = cam.clip_from_world * v4{ in_world, 1 };
        // 
        //     // divide by w to get back to the 1.0f coordinate space
        //     return v3{ v.x, v.y, v.z } / v.w;
        // }

        v3 from_clip_to_world(const CompiledCamera& cam, const v3& in_clip)
        {
            const v4 v = cam.world_from_clip * v4{ in_clip, 1 };

            // divide by w to get back to the 1.0f coordinate space
            return v3{ v.x, v.y, v.z } / v.w;
        }

        r3 from_clip_to_world_ray(const CompiledCamera& cam, const v2& p)
        {
            const auto from = from_clip_to_world(cam, v3{ p, -1.0f });
            const auto to = from_clip_to_world(cam, v3{ p, 1.0f });
            return r3::From_To(from, to);
        }

        v2 to_clip_coord(const Layer& l, const v2& p)
        {
            const auto p01 = to_01(l.screen, p);
            const auto clip = from_01(Rect::From_Left_Right_Top_Bottom(-1, 1, 1, -1), p01);
            return clip;
        }


        r3 from_mouse_to_ray
        (
            const CompiledCamera& camera,
            const Layer& viewport,
            const v2& position
        )
        {
            return from_clip_to_world_ray
            (
                camera,
                to_clip_coord
                (
                    viewport,
                    position
                )
            );
        }


        void update_state(EditorCamera3* self)
        {
            if (self->next_state == nullptr) { return; }
            self->state = std::move(self->next_state);
        }


        EditorCameraStyle3
        get_next_style(EditorCameraStyle3 current_style)
        {
            switch (current_style)
            {
            default:
            case EditorCameraStyle3::fps: return EditorCameraStyle3::orbital;
            case EditorCameraStyle3::orbital: return EditorCameraStyle3::fps;
            }
        }


        ///////////////////////////////////////////////////////////////////////////////////////////////

        CameraFrame get_frame_from_editor(EditorCamera3* editor)
        {
            return
            {
                editor->fps.rotation_angle,
                editor->fps.look_angle,
                editor->fps.position
            };
        }

        void set_frame_for_editor(const CameraFrame& frame, EditorCamera3* editor)
        {
            editor->fps.rotation_angle = frame.rotation_angle;
            editor->fps.look_angle = frame.look_angle;
            editor->fps.position = frame.position;
        }

        ///////////////////////////////////////////////////////////////////////////////////////////////


        std::unique_ptr<detail::EditorCameraState3> make_orbit_camera
        (
            const CameraFrame& start,
            const CompiledCamera& latest_camera,
            const Layer& latest_viewport,
            const v2& latest_mouse,
            bool latest_shift
        );
        std::unique_ptr<detail::EditorCameraState3> make_default_camera();


        ///////////////////////////////////////////////////////////////////////////////////////////////

        struct PanData
        {
            std::optional<v3> collision;
        };

        struct OrbitData
        {
            bool valid;
            v3 center;
            float distance;
            An rotation_angle;
            An look_angle;

            OrbitData(std::optional<v3> collision, const CameraFrame& f)
                : valid(collision.has_value())
                , center(collision.has_value() ? *collision : zero3f)
                , distance(v3::From_To(center, f.position).get_length())
                , rotation_angle(f.rotation_angle)
                , look_angle(f.look_angle)
            {}
        };

        std::optional<float>
            calc_zoom_move(float dx, float dy, float length, EditorCamera3* owner)
        {
            const auto change = dx + dy;
            if (change == 0) { return std::nullopt; }

            const auto suggested_move = static_cast<float>(change) * length * owner->zoom_percent;
            const auto sign = get_sign(change > 0);
            const auto val = eu::min(square(suggested_move), length);
            return sign * eu::min(val, owner->max_zoom_change);
        }


        struct OrbitCamera : EditorCameraState3
        {
            CameraFrame start_frame;
            CompiledCamera camera;
            CompiledCamera latest_camera;
            Layer viewport;
            v2 start_mouse;
            v2 mouse;
            bool shift;

            std::optional<PanData> pan;
            std::optional<OrbitData> orbit;

            OrbitCamera
            (
                // need mouse center
                const CameraFrame& start,
                const CompiledCamera& latest_c,
                const Layer& latest_viewport,
                const v2& latest_mouse,
                bool latest_shift
            )
                : start_frame(start)
                , camera(latest_c)
                , latest_camera(latest_c)
                , viewport(latest_viewport)
                , start_mouse(latest_mouse)
                , mouse(latest_mouse)
                , shift(latest_shift)
            {}

            void update_data(EditorCamera3* owner)
            {
                if (is_panning())
                {
                    orbit.reset();
                    if (pan.has_value() == false)
                    {
                        const auto ray = from_mouse_to_ray(camera, viewport, start_mouse).get_normalized();
                        ASSERT(ray.has_value());
                        if (ray)
                        {
                            pan = PanData
                            {
                                owner->raycast(*ray)
                            };
                        }
                    }
                }
                else
                {
                    pan.reset();
                    if (orbit.has_value() == false)
                    {
                        const auto ray = from_clip_to_world_ray(camera, v2{ 0.0f, 0.0f }).get_normalized();
                        ASSERT(ray.has_value());
                        if (ray)
                        {
                            orbit = OrbitData
                            {
                                owner->raycast(*ray),
                                start_frame
                            };
                        }
                    }
                }
            }

            void update_panning(EditorCamera3* owner)
            {
                if (pan.has_value() == false) { return; }
                if (pan->collision.has_value() == false) { return; }

                // based on https://prideout.net/blog/perfect_panning/

                const auto far_start = get_far_point(start_mouse, camera);
                const auto u = v3::From_To(start_frame.position, *pan->collision).get_length();
                const auto v = v3::From_To(*pan->collision, far_start).get_length();

                const auto far_point = get_far_point(mouse, latest_camera);
                const auto offset = v3::From_To(far_start, far_point) * (-u / v);

                auto new_frame = start_frame;
                new_frame.position += offset;
                detail::set_frame_for_editor(new_frame, owner);
            }

            void update_orbit(EditorCamera3* owner)
            {
                if (orbit.has_value() == false) { return; }
                if (orbit->valid == false) { return; }

                const auto out = FpsController::calc_rotation
                (
                    orbit->rotation_angle, orbit->look_angle
                ).get_local_rui(0.0f, 0.0f, -1.0f);

                const auto new_frame = CameraFrame
                {
                    orbit->rotation_angle,
                    orbit->look_angle,
                    orbit->center + orbit->distance * out
                };
                detail::set_frame_for_editor(new_frame, owner);
            }

            void update_camera(EditorCamera3* owner)
            {
                if (is_panning())
                {
                    update_panning(owner);
                }
                else
                {
                    update_orbit(owner);
                }
            }

            [[nodiscard]] v3 get_far_point(const v2& p, const CompiledCamera& cc) const
            {
                return from_mouse_to_ray(cc, viewport, p).get_point(1.0f);
            }

            [[nodiscard]]
            bool is_panning() const
            {
                return shift;
            }

            void on_mouse_move(EditorCamera3* owner, float dx, float dy) override
            {
                ASSERT(owner != nullptr);

                if (orbit.has_value() && orbit->valid)
                {
                    orbit->rotation_angle += An::from_degrees(-dx * owner->fps.look_sensitivity.get_multiplier_with_sign());
                    orbit->look_angle += An::from_degrees(-dy * owner->fps.look_sensitivity.get_multiplier_with_sign());

                    orbit->rotation_angle.wrap();
                }
            }

            void on_scroll(EditorCamera3* owner, float dx, float dy) override
            {
                // only orbit can zoom
                if (owner->scroll_in_orbit && orbit.has_value() && orbit->valid)
                {
                    const auto move = calc_zoom_move(dx, dy, orbit->distance, owner);
                    if (move)
                    {
                        orbit->distance += *move;
                    }
                }
            }

            void on_key(EditorCamera3*, Key, bool) override
            {}

            void update
            (
                EditorCamera3* owner,
                bool shift_state,
                const v2& m,
                const CompiledCamera& cc,
                const Layer&,
                float
            ) override
            {
                latest_camera = cc;
                bool changed = false;

                if (shift_state != shift)
                {
                    shift = shift_state;
                    changed = true;
                }

                if (is_equal(mouse, m) == false)
                {
                    mouse = m;
                    changed = true;
                }

                if (changed)
                {
                    update_data(owner);
                    mouse = m;
                    update_camera(owner);
                }
            }

            void on_camera_start(EditorCamera3*) override
            {}

            void on_camera_stop(EditorCamera3* owner) override
            {
                owner->next_state = make_default_camera();
            }

            MouseBehaviour get_mouse(const EditorCamera3*) const override
            {
                return MouseBehaviour::wrap_within_window;
            }
        };


        ///////////////////////////////////////////////////////////////////////////////////////////////


        struct DefaultCamera : EditorCameraState3
        {
            bool latest_shift = false;
            v2 latest_mouse = { 0,0 };
            std::optional<CompiledCamera> latest_camera = std::nullopt;
            std::optional<Layer> latest_viewport = std::nullopt;
            bool looking = false;


            void on_mouse_move(EditorCamera3* owner, float dx, float dy) override
            {
                if (owner->style == EditorCameraStyle3::fps)
                {
                    owner->fps.look(dx, dy);
                }
            }


            void on_scroll(EditorCamera3* owner, float dx, float dy) override
            {
                // fps camera can't scroll
                if (owner->style == EditorCameraStyle3::fps) { return; }
                if (latest_viewport.has_value() == false) { return; }
                if (latest_camera.has_value() == false) { return; }

                const auto ray = from_mouse_to_ray(*latest_camera, *latest_viewport, latest_mouse).get_normalized();
                ASSERT(ray.has_value());
                if (ray.has_value() == false) { return; }

                const auto collision = owner->raycast(*ray);

                // todo(Gustav): implement basic zoom if no collision
                if (collision.has_value() == false) { return; }

                const auto dir = v3::From_To(owner->fps.position, *collision);
                const auto length = dir.get_length();
                const auto unit = dir.get_normalized();

                ASSERT(unit.has_value());
                if (unit.has_value() == false) { return; }


                const auto move = calc_zoom_move(dx, dy, length, owner);

                if (move)
                {
                    const auto change = *move * *unit;
                    owner->fps.position += change;
                }
            }


            void
                on_key(EditorCamera3* owner, Key key, bool down) override
            {
                if (owner->style == EditorCameraStyle3::fps)
                {
                    owner->fps.on_key(key, down);
                }
            }


            void
                update
                (
                    EditorCamera3* owner,
                    bool shift,
                    const v2& mouse,
                    const CompiledCamera& camera,
                    const Layer& viewport,
                    float dt
                ) override
            {
                latest_shift = shift;
                latest_mouse = mouse;
                latest_camera = camera;
                latest_viewport = viewport;
                if (owner->style == EditorCameraStyle3::fps)
                {
                    owner->fps.update(dt);
                }
            }


            void on_camera_start(EditorCamera3* owner) override
            {
                if (latest_viewport.has_value() == false) { return; }
                if (latest_camera.has_value() == false) { return; }

                if (owner->style == EditorCameraStyle3::orbital)
                {
                    owner->next_state = make_orbit_camera
                    (
                        detail::get_frame_from_editor(owner),
                        *latest_camera,
                        *latest_viewport,
                        latest_mouse,
                        latest_shift
                    );
                    looking = true;
                }
            }


            void on_camera_stop(EditorCamera3*) override
            {
                looking = false;
            }

            MouseBehaviour get_mouse(const EditorCamera3*) const override
            {
                if (looking)
                {
                    return MouseBehaviour::relative_only;
                }
                else
                {
                    return MouseBehaviour::normal;
                }
            }
        };


        struct LerpCamera : EditorCameraState3
        {
            CameraFrame from;
            CameraFrame to;
            float total_time;
            float timer = 0.0f;

            LerpCamera(EditorCamera3* owner, const CameraFrame& ato, float atime)
                : from{ get_frame_from_editor(owner) }
                , to{ ato }
                , total_time{ atime }
            {}

            void on_mouse_move(EditorCamera3*, float, float) override
            {}

            void on_key(EditorCamera3* owner, Key, bool) override
            {
                owner->next_state = make_default_camera();
            }

            void update
            (
                EditorCamera3* owner,
                bool,
                const v2&,
                const CompiledCamera&,
                const Layer&,
                float dt
            ) override
            {
                timer += dt;
                if (timer >= total_time)
                {
                    set_frame_for_editor(to, owner);
                    owner->next_state = make_default_camera();
                    return;
                }

                const auto factor = easing::apply(owner->lerp_function, timer / total_time);
                const auto frame = CameraFrame
                {
                    lerp_angle(from.rotation_angle, factor, to.rotation_angle),
                    lerp_angle(from.look_angle, factor, to.look_angle),
                    lerp_v3(from.position, factor, to.position)
                };

                set_frame_for_editor(frame, owner);
            }

            void on_scroll(EditorCamera3*, float, float) override {}
            void on_camera_start(EditorCamera3*) override {}
            void on_camera_stop(EditorCamera3*) override {}

            MouseBehaviour get_mouse(const EditorCamera3*) const override { return MouseBehaviour::normal; }
        };


        void
            set_default_state(EditorCamera3* cam)
        {
            cam->state = make_default_camera();
        }



        ///////////////////////////////////////////////////////////////////////////////////////////


        std::unique_ptr<detail::EditorCameraState3> make_orbit_camera
        (
            const CameraFrame& start,
            const CompiledCamera& latest_camera,
            const Layer& latest_viewport,
            const v2& latest_mouse,
            bool latest_shift
        )
        {
            return std::make_unique<detail::OrbitCamera>(start, latest_camera, latest_viewport, latest_mouse, latest_shift);
        }


        std::unique_ptr<detail::EditorCameraState3> make_default_camera()
        {
            return std::make_unique<detail::DefaultCamera>();
        }

        std::unique_ptr<detail::EditorCameraState3> make_lerp_camera(EditorCamera3* owner, const CameraFrame& to, float time)
        {
            return std::make_unique<detail::LerpCamera>(owner, to, time);
        }
    }
}

namespace eu::core
{
    std::string to_string(const CameraFrame& f)
    {
        return fmt::format("[{} {} {}]", f.rotation_angle, f.look_angle, f.position);
    }

    EditorCamera3::EditorCamera3()
    {
        // todo(Gustav): default to inverted? or don't subtract delta values
        fps.look_sensitivity.inverted = true;
        fps.look_angle = An::from_degrees(-30.0f);
        detail::set_default_state(this);

        const auto default_frame = detail::get_frame_from_editor(this);
        for(int index=0; index<EditorCamera3::max_stored_index; index+=1)
        {
            stored_cameras.emplace_back(default_frame);
        }
    }


    void
    EditorCamera3::update
    (
        bool shift_state,
        const v2& mouse,
        const CompiledCamera& camera,
        const Layer& viewport,
        float dt
    )
    {
        if(state == nullptr) { return; }
        state->update(this, shift_state, mouse, camera, viewport, dt);
        detail::update_state(this);
    }


    void
    EditorCamera3::on_mouse_move(float dx, float dy)
    {
        if(state == nullptr) { return; }
        state->on_mouse_move(this, dx, dy);
        detail::update_state(this);
    }


    void
    EditorCamera3::on_scroll(float dx, float dy)
    {
        if(state == nullptr) { return; }
        state->on_scroll(this, dx, dy);
        detail::update_state(this);
    }


    void
    EditorCamera3::on_key(Key key, bool down)
    {
        if(state == nullptr) { return; }
        state->on_key(this, key, down);
        detail::update_state(this);
    }


    void
    EditorCamera3::on_camera_start()
    {
        if(state == nullptr) { return; }
        state->on_camera_start(this);
        detail::update_state(this);
    }


    void
    EditorCamera3::on_camera_stop()
    {
        fps.is_left_down = false;
        fps.is_right_down = false;
        fps.is_forward_down = false;
        fps.is_backward_down = false;
        fps.is_up_down = false;
        fps.is_down_down = false;

        if(state == nullptr) { return; }
        state->on_camera_stop(this);
        detail::update_state(this);
    }


    bool
    EditorCamera3::is_camera_orbit() const
    {
        return style == EditorCameraStyle3::orbital;
    }


    void
    EditorCamera3::toggle_camera_orbit()
    {
        style = detail::get_next_style(style);
    }

    void
    EditorCamera3::save_camera(int id)
    {
        ASSERTX(id < EditorCamera3::max_stored_index, id, EditorCamera3::max_stored_index);
        const auto index = sizet_from_int(id);
        const auto frame = detail::get_frame_from_editor(this);
        stored_cameras[index] = frame;
    }

    void
    EditorCamera3::load_camera(int id)
    {
        ASSERTX(id < EditorCamera3::max_stored_index, id, EditorCamera3::max_stored_index);
        const auto index = sizet_from_int(id);
        const auto& frame = stored_cameras[index];
        apply_frame(frame);
    }


    void
    EditorCamera3::focus(const SphereAndPosition& s, const Camera& cam)
    {
        const auto from = detail::get_frame_from_editor(this);

        // algorithm: https://stackoverflow.com/a/32836605
        fps.look_in_direction(v3::From_To(fps.position, s.center).get_normalized().value_or(kk::in));
        const auto distance = (s.sphere.radius * 2.0f) / tan(cam.fov / 2.0f);
        fps.position = s.center  + fps.get_rotation().get_local_out() * distance;
        
        
        const auto to = detail::get_frame_from_editor(this);
        detail::set_frame_for_editor(from, this);
        apply_frame(to);
    }


    void
    EditorCamera3::apply_frame(const CameraFrame& frame)
    {
        if(animate_camera)
        {
            next_state = detail::make_lerp_camera(this, frame, camera_lerp_time);
        }
        else
        {
            detail::set_frame_for_editor(frame, this);
        }
    }


    MouseBehaviour
    EditorCamera3::get_mouse() const
    {
        if(state == nullptr) { return MouseBehaviour::normal; }
        return state->get_mouse(this);
    }

    std::optional<nr3> from_mouse_to_unit_ray(const CompiledCamera& camera, const Layer& viewport, const v2& mouse)
    {
        return detail::from_mouse_to_ray(camera, viewport, mouse).get_normalized();
    }
}
