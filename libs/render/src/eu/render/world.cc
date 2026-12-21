#include "eu/render/world.h"

#include "eu/assert/assert.h"

#include "eu/core/geom.extract.h"
#include "eu/core/vertex_layout.h"
#include "eu/core/mesh.h"

#include "eu/render/opengl_utils.h"
#include "eu/render/shader.h"
#include "eu/render/renderer.h"
#include "eu/render/texture.file.h"

#include <utility>

namespace eu::render
{

CompiledGeom::CompiledGeom(u32 b, u32 a, u32 e, const core::CompiledGeomVertexAttributes& att, i32 tc)
	: vbo(b)
	, vao(a)
	, ebo(e)
	, number_of_triangles(tc)
	, debug_types(att.debug_types.begin(), att.debug_types.end())

{
}

CompiledGeom_TransformInstance::CompiledGeom_TransformInstance(
	u32 iv, std::size_t mi, u32 b, u32 a, u32 e, const core::CompiledGeomVertexAttributes& att, i32 tc
)
	: instance_vbo(iv)
	, max_instances(mi)
	, vbo(b)
	, vao(a)
	, ebo(e)
	, number_of_triangles(tc)
	, debug_types(att.debug_types.begin(), att.debug_types.end())

{
}

std::shared_ptr<CompiledMesh> make_compiled_mesh(const std::string& name, std::shared_ptr<CompiledGeom> geom, std::shared_ptr<CompiledMaterial> material)
{
    auto ret = std::make_shared<CompiledMesh>();

    ret->geoms.emplace_back(name, m4_identity, std::vector<CompiledMeshGeom>{ {.geom = std::move(geom), .material = 0} });
    ret->materials.emplace_back(std::move(material));

    return ret;
}

std::shared_ptr<MeshInstance> make_mesh_instance(std::shared_ptr<CompiledMesh> mesh)
{
	auto instance = std::make_shared<MeshInstance>();
	instance->mesh = std::move(mesh);
	return instance;
}

std::shared_ptr<MeshInstance_TransformInstanced> make_mesh_instance(
	std::shared_ptr<CompiledGeom_TransformInstance> geom, std::shared_ptr<CompiledMaterial> mat
)
{
	auto instance = std::make_shared<MeshInstance_TransformInstanced>();
	instance->geom = std::move(geom);
	instance->material = std::move(mat);
	return instance;
}

std::shared_ptr<CompiledGeom> compile_geom(DEBUG_LABEL_ARG_MANY const core::Geom& geom, const core::CompiledGeomVertexAttributes& geom_layout)
{
	const auto ex = extract_geom(geom, geom_layout);

	const auto vao = create_vertex_array();
	glBindVertexArray(vao);
	SET_DEBUG_LABEL_NAMED(vao, DebugLabelFor::vertex_array, fmt::format("VERT {}", debug_label));

	const auto vbo = create_buffer();
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	SET_DEBUG_LABEL_NAMED(vbo, DebugLabelFor::buffer, fmt::format("ARR BUF {}", debug_label));
	glBufferData(GL_ARRAY_BUFFER, glsizeiptr_from_sizet(ex.data.size()), ex.data.data(), GL_STATIC_DRAW);

	const auto get_type = [](const core::ExtractedAttribute& extracted) -> GLenum
	{
		switch (extracted.type)
		{
		case core::ExtractedAttributeType::float_type: return GL_FLOAT;
		default: DIE("invalid extracted attribute"); return GL_FLOAT;
		}
	};

	const auto stride = ex.stride;
	int attrib_location = 0;
	std::size_t offset = 0;
	for (const auto& att: ex.attributes)
	{
		constexpr auto normalize = false;
		glVertexAttribPointer(
			gluint_from_int(attrib_location),
			att.count,
			get_type(att),
			normalize ? GL_TRUE : GL_FALSE,
			glsizei_from_sizet(stride),
			reinterpret_cast<void*>(offset)
		);
		glEnableVertexAttribArray(gluint_from_int(attrib_location));

		attrib_location += 1;
		offset += att.size;
	}


	const auto ebo = create_buffer();
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	SET_DEBUG_LABEL_NAMED(ebo, DebugLabelFor::buffer, fmt::format("IND BUF {}", debug_label));

	glBufferData(
		GL_ELEMENT_ARRAY_BUFFER,
		glsizeiptr_from_sizet(sizeof(u32) * ex.indices.size()),
		ex.indices.data(),
		GL_STATIC_DRAW
	);

	return std::make_shared<CompiledGeom>(vbo, vao, ebo, geom_layout, ex.face_size);
}

CompiledGeom::~CompiledGeom()
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	destroy_buffer(ebo);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	destroy_buffer(vbo);

	glBindVertexArray(0);
	destroy_vertex_array(vao);
}

std::shared_ptr<CompiledGeom_TransformInstance> compile_geom_with_transform_instance(
	DEBUG_LABEL_ARG_MANY
	const core::Geom& geom, const core::CompiledGeomVertexAttributes& geom_layout, std::size_t max_instances
)
{
	const auto ex = extract_geom(geom, geom_layout);

	const auto vao = create_vertex_array();
	glBindVertexArray(vao);
	SET_DEBUG_LABEL_NAMED(vao, DebugLabelFor::vertex_array, fmt::format("VERT (in) {}", debug_label));

	const auto vbo = create_buffer();
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	SET_DEBUG_LABEL_NAMED(vbo, DebugLabelFor::buffer, fmt::format("ARR BUF (in) {}", debug_label));
	glBufferData(GL_ARRAY_BUFFER, glsizeiptr_from_sizet(ex.data.size()), ex.data.data(), GL_STATIC_DRAW);

	const auto get_type = [](const core::ExtractedAttribute& extracted) -> GLenum
	{
		switch (extracted.type)
		{
		case core::ExtractedAttributeType::float_type: return GL_FLOAT;
		default: DIE("invalid extracted attribute"); return GL_FLOAT;
		}
	};

	const auto stride = ex.stride;
	int attrib_location = 0;
	std::size_t offset = 0;
	for (const auto& att: ex.attributes)
	{
		constexpr auto normalize = false;
		glVertexAttribPointer(
			gluint_from_int(attrib_location),
			att.count,
			get_type(att),
			normalize ? GL_TRUE : GL_FALSE,
			glsizei_from_sizet(stride),
			reinterpret_cast<void*>(offset)
		);
		glEnableVertexAttribArray(gluint_from_int(attrib_location));

		attrib_location += 1;
		offset += att.size;
	}

	// finally bind instance_vbo data, use a dummy data since the data will be uploaded before rendering
	// todo(Gustav): is dynamic draw correct?
	const auto instance_vbo = create_buffer();
	glBindBuffer(GL_ARRAY_BUFFER, instance_vbo);
	SET_DEBUG_LABEL_NAMED(instance_vbo, DebugLabelFor::buffer, fmt::format("ARRAY BUF (trans in) {}", debug_label));
	constexpr auto instance_size = sizeof(float) * 16;
	glBufferData(GL_ARRAY_BUFFER, glsizeiptr_from_sizet(instance_size * max_instances), nullptr, GL_DYNAMIC_DRAW);

	for (int matrix = 0; matrix < 4; matrix += 1)
	{
		const auto attribute = gluint_from_int(attrib_location + matrix);
		glVertexAttribPointer(
			attribute,
			4,
			GL_FLOAT,
			GL_FALSE,
			instance_size,
			reinterpret_cast<void*>(sizeof(v4) * static_cast<std::size_t>(matrix))
		);
		glEnableVertexAttribArray(attribute);
		glVertexAttribDivisor(attribute, 1);
	}

	const auto ebo = create_buffer();
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	SET_DEBUG_LABEL_NAMED(ebo, DebugLabelFor::buffer, fmt::format("IND BUF (in) {}", debug_label));
	glBufferData(
		GL_ELEMENT_ARRAY_BUFFER,
		glsizeiptr_from_sizet(sizeof(u32) * ex.indices.size()),
		ex.indices.data(),
		GL_STATIC_DRAW
	);

	return std::make_shared<CompiledGeom_TransformInstance>(
		instance_vbo, max_instances, vbo, vao, ebo, geom_layout, ex.face_size
	);
}

std::shared_ptr<CompiledMaterial> compile_material(const core::Material& mat, const Renderer* shaders, TextureCache* textures)
{
    if (mat.unlit)
    {
        auto ret = shaders->make_unlit_material();
        ret->color = mat.color;
        ret->alpha = mat.alpha;
        ret->texture = textures->load_color_texture(mat.diffuse, ColorData::color_data);
        return ret;
    }
    else
    {
        auto ret = shaders->make_default_material();

        ret->color = mat.color;
        ret->alpha = mat.alpha;
        ret->ambient_tint = mat.ambient_tint;
        ret->specular_color = mat.specular_color;
        ret->shininess = mat.shininess;
        ret->emissive_factor = mat.emissive_factor;

        ret->diffuse = textures->load_color_texture(mat.diffuse, ColorData::color_data);
        ret->specular = textures->load_color_texture(mat.specular, ColorData::non_color_data);
        ret->emissive = textures->load_color_texture(mat.emissive, ColorData::non_color_data);

        return ret;
    }
}

CompiledMesh compile_mesh(DEBUG_LABEL_ARG_MANY const core::Mesh& mesh, const core::CompiledGeomVertexAttributes& geom_layout, const Renderer* shaders, TextureCache* textures)
{
    CompiledMesh ret;

    for (const auto& mat: mesh.materials)
    {
        ret.materials.emplace_back(compile_material(mat, shaders, textures));
    }

    for (const auto& meshes : mesh.geoms)
    {
        CompiledTransformedGeom trans{
            .name = meshes.name,
            .transform = meshes.transform,
            .geoms = {}
        };
        for (const auto& geom : meshes.geoms)
        {
            auto compiled = compile_geom(USE_DEBUG_LABEL_MANY(debug_label) geom.geom, geom_layout);
            trans.geoms.emplace_back(compiled, geom.material);
        }
        ret.geoms.emplace_back(trans);
    }

    return ret;
}

void render_geom(const CompiledGeom& geom)
{
	ASSERT(is_bound_for_shader(geom.debug_types));
	glBindVertexArray(geom.vao);
	glDrawElements(GL_TRIANGLES, geom.number_of_triangles * 3, GL_UNSIGNED_INT, nullptr);
}

void render_geom_instanced(const MeshInstance_TransformInstanced& instanced)
{
	auto* geom = instanced.geom.get();
	ASSERT(is_bound_for_shader(geom->debug_types));
	ASSERT(! instanced.world_from_locals.empty());

	for (std::size_t start_index = 0; start_index < instanced.world_from_locals.size();
		 start_index += instanced.geom->max_instances)
	{
		const std::size_t step_size
			= std::min(instanced.world_from_locals.size() - start_index, instanced.geom->max_instances);
		glBindBuffer(GL_ARRAY_BUFFER, instanced.geom->instance_vbo); // todo(Gustav): move outside of loop
		glBufferSubData(
			GL_ARRAY_BUFFER, 0, glsizeiptr_from_sizet(sizeof(m4) * step_size), &instanced.world_from_locals[start_index]
		);

		glBindVertexArray(geom->vao);  // todo(Gustav): move outside of loop
		glDrawElementsInstanced(
			GL_TRIANGLES,
			geom->number_of_triangles * 3,
			GL_UNSIGNED_INT,
			nullptr,
			glsizei_from_sizet(step_size)
		);
	}
}

CompiledGeom_TransformInstance::~CompiledGeom_TransformInstance()
{
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	destroy_buffer(ebo);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	destroy_buffer(vbo);
	destroy_buffer(instance_vbo);

	glBindVertexArray(0);
	destroy_vertex_array(vao);
}

core::CameraVectors create_vectors(const DirectionalLight& p)
{
	return core::create_vectors(p.rotation);
}

}  //  namespace eu::render
