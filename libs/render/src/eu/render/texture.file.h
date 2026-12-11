#pragma once

#include "eu/core/hash.h"
#include "eu/render/texture.h"

namespace eu::render
{
struct TextureReference
{
    std::string path;
    ColorData color_data;
};
bool operator==(const TextureReference& lhs, const TextureReference& rhs);
}
HASH_DEF_DECLARE(eu::render::TextureReference)

namespace eu::render
{

std::shared_ptr<eu::render::Texture2d> load_texture(const std::string& path, eu::render::ColorData cd,
    eu::render::TextureEdge texture_edge = eu::render::TextureEdge::repeat,
    eu::render::Transparency transparency = eu::render::Transparency::exclude);

struct TextureCache
{
    std::unordered_map<TextureReference, std::shared_ptr<eu::render::Texture2d>> textures;

    std::shared_ptr<Texture2d> load_color_texture(const std::optional<std::string>& path, ColorData cd);
};

}
