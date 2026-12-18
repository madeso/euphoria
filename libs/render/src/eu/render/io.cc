#include "eu/render/io.h"

#include "eu/io/file.h"

namespace eu::render
{



eu::render::ShaderSource load_shader(const std::string& name)
{
    return {
        .vertex = eu::io::string_from_file(name + ".vert.glsl"),
        .fragment = eu::io::string_from_file(name + ".frag.glsl")
    };
}

eu::Size size_from_v2(const eu::v2& v)
{
    return eu::Size{ .width = eu::int_from_float(v.x), .height = eu::int_from_float(v.y) };
}

std::shared_ptr<eu::render::Texture2d> create_texture(DEBUG_LABEL_ARG_MANY eu::core::SingleColor pixel_color, eu::render::ColorData cd)
{
    return std::make_shared<eu::render::Texture2d>(
        load_image_from_color(SEND_DEBUG_LABEL_MANY(debug_label) pixel_color, eu::render::TextureEdge::repeat, eu::render::TextureRenderStyle::pixel, eu::render::Transparency::exclude, cd)
    );
}


}
