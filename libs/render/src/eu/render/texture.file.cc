#include "eu/render/texture.file.h"

#include "eu/io/file.h"

#include "eu/render/texture.h"
#include "eu/render/texture.io.h"

namespace eu::render
{

bool operator==(const TextureReference& lhs, const TextureReference& rhs)
{
    return lhs.path == rhs.path
        && lhs.color_data == rhs.color_data;
}

std::shared_ptr<Texture2d> load_texture(const std::string& path, ColorData cd, TextureEdge texture_edge, Transparency transparency)
{
    const auto bin = io::bytes_from_file(path);
    return std::make_shared<Texture2d>(
        load_image_from_embedded(SEND_DEBUG_LABEL_MANY(path) embedded_binary { reinterpret_cast<const unsigned int*>(bin.data()), static_cast<unsigned int>(bin.size()) }, texture_edge, eu::render::TextureRenderStyle::mipmap, transparency, cd)
    );
}

std::shared_ptr<Texture2d> TextureCache::load_color_texture(const std::optional<std::string>& path, ColorData cd)
{
    if (path.has_value() == false) return {};

    const auto ref = TextureReference{
        .path = *path,
        .color_data = cd
    };

    const auto found = textures.find(ref);
    if (found != textures.end())
    {
        return found->second;
    }
    
    const auto loaded = load_texture(ref.path, ref.color_data);
    textures.insert_or_assign(ref, loaded);
    return loaded;
}

}

HASH_DEF_BEGIN(eu::render::TextureReference)
    HASH_DEF(path)
    HASH_DEF(color_data)
HASH_DEF_END()
