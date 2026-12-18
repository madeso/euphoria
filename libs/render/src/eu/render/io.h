#pragma once

#include "eu/render/shader.source.h"
#include "eu/render/texture.h"

namespace eu::render
{

eu::render::ShaderSource load_shader(const std::string& name);
eu::Size size_from_v2(const eu::v2& v);
std::shared_ptr<eu::render::Texture2d> create_texture(DEBUG_LABEL_ARG_MANY eu::core::SingleColor pixel_color, eu::render::ColorData cd);

}
