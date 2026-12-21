#pragma once

namespace eu::core
{
    enum class ViewportStyle { black_bars, extended };

    struct Layer
    {
        Rect viewport_aabb_in_worldspace;
        Rect screen;

        [[nodiscard]] v2 mouse_to_world(const v2& p) const;
    };


    struct LayoutData
    {
        ViewportStyle style;
        float requested_width;
        float requested_height;
    };

    struct LerpData
    {
        LayoutData lhs;
        LayoutData rhs;
        float t;
    };

    struct InputCommand
    {
        Size size;
    };

    Layer with_layer(const InputCommand& rc, const LayoutData& ld);
    Layer with_layer(const InputCommand& rc, const LerpData& ld);


    // "internal" intermediate api

    /// \ref Layer is probably the struct that you need
    struct ViewportDef
    {
        Rect screen_rect;

        float virtual_width;
        float virtual_height;
    };

    Layer create_layer(const ViewportDef& vp);
    ViewportDef create_viewport(const LayoutData& ld, const Size& size);
    ViewportDef create_viewport(const LerpData& ld, const Size& size);
    bool is_fullscreen(const LerpData& ld);
}
