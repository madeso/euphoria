#include "eu/render/canvas.h"

#include "dependency_glad.h"

#include "eu/assert/assert.h"
#include "eu/base/rect.h"
#include "eu/base/cint.h"
#include "eu/base/mat4.h"

#include "eu/render/shader.h"
#include "eu/render/texture.h"
#include "eu/render/opengl_utils.h"
#include "eu/render/state.h"


using namespace std::literals;


namespace internal
{
    namespace
    {
        using namespace eu;
        using namespace eu::render;

        void add_vertex(SpriteBatch* batch, const Vertex2& v)
        {
            batch->data.push_back(v.position.x);
            batch->data.push_back(v.position.y);
            batch->data.push_back(v.position.z);

            batch->data.push_back(v.color.rgb.r);
            batch->data.push_back(v.color.rgb.g);
            batch->data.push_back(v.color.rgb.b);
            batch->data.push_back(v.color.alpha);

            batch->data.push_back(v.texturecoord.x);
            batch->data.push_back(v.texturecoord.y);
        }

        RenderLayer2 create_layer2(const RenderCommand& rc, const core::ViewportDef& vp)
        {
            set_gl_viewport(vp.screen_rect);

            // prepare for 2d rendering
            StateChanger{ rc.states }
                .depth_test(false)
                .blend_mode(Blend::src_alpha, Blend::one_minus_src_alpha)
                .blending(true);

            const auto camera = m4_identity;
            const auto projection = m4::Create_Ortho_Lrud(0.0f, vp.virtual_width, vp.virtual_height, 0.0f, -1.0f, 1.0f);

            rc.render->quad_shader.use();
            rc.render->quad_shader.set_mat(rc.render->view_projection_uniform, projection);
            rc.render->quad_shader.set_mat(rc.render->transform_uniform, camera);

            // todo(Gustav): transform viewport according to the camera
            return RenderLayer2{ core::create_layer(vp), &rc.render->batch };
        }

        RenderLayer3 create_layer3(const RenderCommand&, const core::ViewportDef& vp)
        {
            // set_gl_viewport(vp.screen_rect);

            // todo(Gustav): prepare states for 3d rendering
            // StateChanger{rc.states}.depth_test(true).blending(false);

            return RenderLayer3{ core::create_layer(vp) };
        }


    }
}




namespace eu::render
{

SpriteBatch::SpriteBatch(State* the_states, ShaderProgram* quad_shader, Render2* r)
    : states(the_states)
    , render(r)
    , white_texture
    (
        load_image_from_color
        (
            SEND_DEBUG_LABEL_MANY("white_texture")
            core::color_from_rgba(255, 255, 255, 255),
            TextureEdge::clamp,
            TextureRenderStyle::pixel,
            Transparency::include,
            ColorData::dont_care
        )
    )
{
    quad_shader->use();

    glGenVertexArrays(1, &va);
    glBindVertexArray(va);

    constexpr auto vertex_size = 9 * sizeof(float);
    constexpr auto max_vertices = 4 * max_quads;
    constexpr auto max_indices = 6 * max_quads;

    glGenBuffers(1, &vb);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBufferData(GL_ARRAY_BUFFER, vertex_size * max_vertices, nullptr, GL_DYNAMIC_DRAW);

    auto relative_offset = [](unsigned int i)
    {
        return reinterpret_cast<void*>(i * sizeof(float));
    };

    unsigned int offset = 0;

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, vertex_size, relative_offset(offset));
    offset += 3;

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, vertex_size, relative_offset(offset));
    offset += 4;

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, vertex_size, relative_offset(offset));
    offset += 2;


    std::vector<u32> indices;
    indices.reserve(max_indices);

    for(auto quad_index=0; quad_index<max_quads; quad_index+=1)
    {
        const auto base = quad_index * 4;
        indices.emplace_back(base + 0);
        indices.emplace_back(base + 1);
        indices.emplace_back(base + 2);

        indices.emplace_back(base + 2);
        indices.emplace_back(base + 3);
        indices.emplace_back(base + 0);
    }

    ASSERT(max_indices == indices.size());

    glGenBuffers(1, &ib);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, max_indices * sizeof(u32), indices.data(), GL_STATIC_DRAW);
}


SpriteBatch::~SpriteBatch()
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &ib);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteBuffers(1, &vb);

    glBindVertexArray(0);
    glDeleteVertexArrays(1, &va);
}


void SpriteBatch::quad(std::optional<const Texture2d*> texture_argument, const Vertex2& v0, const Vertex2& v1, const Vertex2& v2, const Vertex2& v3)
{
    const Texture2d* texture = texture_argument.value_or(&white_texture);

    if(quads == max_quads)
    {
        submit();
    }

    if(current_texture == nullptr)
    {
        current_texture = texture;
    }
    else if (current_texture != texture)
    {
        submit();
        current_texture = texture;
    }

    quads += 1;

    internal::add_vertex(this, v0);
    internal::add_vertex(this, v1);
    internal::add_vertex(this, v2);
    internal::add_vertex(this, v3);
}

void Quad::draw(SpriteBatch* batch, const Rect& scr)
{
    const auto tc = texturecoord.value_or(Rect::From_Size({1.0f, 1.0f}));
    const auto size = scr.get_size();
    const auto local_offset =  size * (rotation ? rotation->center : v2{0.5f, 0.5f});
    const auto offset = scr.get_bottom_left() + local_offset;

    const auto rotate = [&](const v2& p)
    {
        if (rotation.has_value() == false)
        {
            return v3{ p.x, p.y, 0.0f };
        }
        const auto local = p - offset;
        const auto trans = local.get_rotated(rotation->angle);
        const auto rotated = trans + offset;
        return v3{ rotated.x, rotated.y, 0.0f };
    };

    batch->quad
    (
        texture,
        {.position = rotate({scr.left, scr.bottom}), .color = tint, .texturecoord = {tc.left, tc.bottom}},
        {.position = rotate({scr.right, scr.bottom}), .color = tint, .texturecoord = {tc.right, tc.bottom}},
        {.position = rotate({scr.right, scr.top}), .color = tint, .texturecoord = {tc.right, tc.top}},
        {.position = rotate({scr.left, scr.top}), .color = tint, .texturecoord = {tc.left, tc.top}}
    );
}

void SpriteBatch::submit()
{
    if(quads == 0)
    {
        return;
    }

    bind_texture_2d(states, render->texture_uniform, *current_texture);
    glBindVertexArray(va);

    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBufferSubData
    (
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(sizeof(float) * data.size()),
        static_cast<const void*>(data.data())
    );
    glDrawElements(GL_TRIANGLES, 6 * quads, GL_UNSIGNED_INT, nullptr);

    data.resize(0);
    quads = 0;
    current_texture = nullptr;
}


Render2::Render2(State* states)
    // todo(Gustav): move quad_description and quad_layout to a separate setup
    : quad_description
    (
        {
            {.type = core::VertexType::position2xy, .name = "position"},
            {.type = core::VertexType::color4, .name = "color"},
            {.type = core::VertexType::texture2, .name = "uv"}
        }
    )
    , quad_layout
    (
        compile_shader_layout(core::compile_attribute_layouts({quad_description}), quad_description, std::nullopt, std::nullopt)
    )
    , quad_shader
    (
        SEND_DEBUG_LABEL_MANY("QUAD SHADER")
        R"glsl(
            #version 450 core
            in vec3 position;
            in vec4 color;
            in vec2 uv;

            uniform mat4 view_projection;
            uniform mat4 transform;

            out vec4 varying_color;
            out vec2 varying_uv;

            void main()
            {
                varying_color = color;
                varying_uv = uv;
                gl_Position = view_projection * transform * vec4(position, 1.0);
            }
        )glsl",
        R"glsl(
            #version 450 core

            in vec4 varying_color;
            in vec2 varying_uv;

            uniform sampler2D uniform_texture;

            out vec4 color;

            void main()
            {
                color = texture(uniform_texture, varying_uv) * varying_color;
            }
        )glsl",
        quad_layout
    )
    , view_projection_uniform(quad_shader.get_uniform("view_projection"))
    , transform_uniform(quad_shader.get_uniform("transform"))
    , texture_uniform(quad_shader.get_uniform("uniform_texture"))
    , batch(states, &quad_shader, this)
{
    setup_textures(&quad_shader, {&texture_uniform});

    // todo(Gustav): verify mesh layout with SpriteBatch
}


RenderLayer2::~RenderLayer2()
{
    batch->submit();
}


RenderLayer2::RenderLayer2(const Layer& l, SpriteBatch* b)
    : Layer(l)
    , batch(b)
{
}

RenderLayer3::RenderLayer3(const Layer& l)
    : Layer(l)
{
}

void
RenderCommand::clear(const Rgb& color, const core::LayoutData& ld) const
{
    if(ld.style == core::ViewportStyle::extended)
    {
        glClearColor(color.r, color.g, color.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    else
    {
        auto l = with_layer2(*this, ld);
        Quad{ .tint = color }.draw(l.batch, l.viewport_aabb_in_worldspace);
    }
}




void
RenderCommand::clear(const Rgb& color, const core::LerpData& ld) const
{
    if(core::is_fullscreen(ld))
    {
        glClearColor(color.r, color.g, color.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    else
    {
        auto l = with_layer2(*this, ld);
        Quad{ .tint = color }.draw(l.batch, l.viewport_aabb_in_worldspace);
    }
}


RenderLayer2 with_layer2(const RenderCommand& rc, const core::LayoutData& ld)
{
    const auto vp = core::create_viewport(ld, rc.size);
    return internal::create_layer2(rc, vp);
}


RenderLayer3 with_layer3(const RenderCommand& rc, const core::LayoutData& ld)
{
    const auto vp = core::create_viewport(ld, rc.size);
    return internal::create_layer3(rc, vp);
}






RenderLayer2 with_layer2(const RenderCommand& rc, const core::LerpData& ld)
{
    const auto vp = core::create_viewport(ld, rc.size);
    return internal::create_layer2(rc, vp);
}


RenderLayer3 with_layer3(const RenderCommand& rc, const core::LerpData& ld)
{
    const auto vp = core::create_viewport(ld, rc.size);
    return internal::create_layer3(rc, vp);
}


}
