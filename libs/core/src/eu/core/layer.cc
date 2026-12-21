#include "eu/core/layer.h"

namespace
{
    namespace internal
    {
        using namespace eu;
        using namespace eu::core;

        ViewportDef
            fit_with_black_bars
            (
                float width,
                float height,
                int window_width,
                int window_height
            )
        {
            ASSERTX(width > 0, width);
            ASSERTX(height > 0, height);
            ASSERTX(window_width >= 0, window_width);
            ASSERTX(window_height >= 0, window_height);
            const float w = float_from_int(window_width) / width;
            const float h = float_from_int(window_height) / height;
            const float s = std::min(w, h);
            ASSERTX(s > 0, s, w, h);
            const float new_width = width * s;
            const float new_height = height * s;

            return ViewportDef
            {
                .screen_rect = Rect::From_Size({new_width, new_height}).with_bottom_left_at
                ({
                    (float_from_int(window_width) - new_width) / 2.0f,
                    (float_from_int(window_height) - new_height) / 2.0f
                }),
                .virtual_width = width,
                .virtual_height = height
            };
        }


        float
            determine_extend_scale(float scale, float height, int window_height)
        {
            const auto scaled_height = height * scale;
            const auto s = static_cast<float>(window_height) / scaled_height;
            return s;
        }


        ViewportDef
            extended_viewport
            (
                float width,
                float height,
                int window_width,
                int window_height
            )
        {
            ASSERTX(width > 0, width);
            ASSERTX(height > 0, height);
            ASSERTX(window_width >= 0, window_width);
            ASSERTX(window_height >= 0, window_height);
            const auto w = float_from_int(window_width) / width;
            const auto h = float_from_int(window_height) / height;
            const auto r = Rect::From_Size({ float_from_int(window_width), float_from_int(window_height) }).with_bottom_left_at({ 0, 0 });
            if (w < h)
            {
                const auto s = determine_extend_scale(w, height, window_height);
                return ViewportDef{ .screen_rect = r, .virtual_width = width, .virtual_height = height * s };
            }
            else
            {
                const auto s = determine_extend_scale(h, width, window_width);
                return ViewportDef{ .screen_rect = r, .virtual_width = width * s, .virtual_height = height };
            }
        }


        float lerp(float lhs, float t, float rhs)
        {
            return lhs + t * (rhs - lhs);
        }

        Rect lerp(const Rect& lhs, float t, const Rect& rhs)
        {
#define V(x) lerp(lhs.x, t, rhs.x)
            return Rect::From_Left_Right_Top_Bottom
            (
                V(left),
                V(right),
                V(top),
                V(bottom)
            );
#undef V
        }


        [[nodiscard]]
        ViewportDef
            lerp
            (
                const ViewportDef& lhs,
                float t,
                const ViewportDef& rhs
            )
        {
#define V(x) lerp(lhs.x, t, rhs.x)
            return
            {
                .screen_rect = V(screen_rect),
                .virtual_width = V(virtual_width),
                .virtual_height = V(virtual_height)
            };
#undef V
        }
    }
}

namespace eu::core
{

    v2 Layer::mouse_to_world(const v2& p) const
    {
        // transform from mouse pixels to window 0-1
        const auto n = to_01(screen, p);
        return from_01(viewport_aabb_in_worldspace, n);
    }


    Layer with_layer(const InputCommand& rc, const LayoutData& ld)
    {
        const auto vp = create_viewport(ld, rc.size);
        return create_layer(vp);
    }


    Layer with_layer(const InputCommand& rc, const LerpData& ld)
    {
        const auto vp = create_viewport(ld, rc.size);
        return create_layer(vp);
    }

    Layer create_layer(const ViewportDef& vp)
    {
        return { .viewport_aabb_in_worldspace = Rect::From_Size({vp.virtual_width, vp.virtual_height}), .screen = vp.screen_rect };
    }

    ViewportDef create_viewport(const LayoutData& ld, const Size& size)
    {
        if (ld.style == ViewportStyle::black_bars)
        {
            return internal::fit_with_black_bars(ld.requested_width, ld.requested_height, size.width, size.height);
        }
        else
        {
            return internal::extended_viewport(ld.requested_width, ld.requested_height, size.width, size.height);
        }
    }


    ViewportDef create_viewport(const LerpData& ld, const Size& size)
    {
        return internal::lerp
        (
            create_viewport(ld.lhs, size),
            ld.t,
            create_viewport(ld.rhs, size)
        );
    }


    bool is_fullscreen(const LerpData& ld)
    {
        if (ld.lhs.style == ld.rhs.style || (ld.t <= 0.0f || ld.t >= 1.0f))
        {
            const auto style = ld.t >= 1.0f ? ld.rhs.style : ld.lhs.style;
            return style == ViewportStyle::extended;
        }

        return false;
    }
}
