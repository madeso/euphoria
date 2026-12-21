#pragma once

// #include "eu/render/color.h"
#include "eu/render/texture.h"
#include "eu/render/assets.h"

#include <memory>
#include <optional>

namespace eu::core
{
struct CompiledCamera;
}

namespace eu::render
{
struct LoadedShader_Default_Container;
struct LoadedShader_Unlit_Container;
struct RenderSettings;
struct Lights;
struct State;

/** \addtogroup render Renderer
 *  @{
*/

/// All loaded/known shaders
struct ShaderResource;
struct RenderContext;

/// Base class for all materials
struct CompiledMaterial
{
	CompiledMaterial() = default;
	virtual ~CompiledMaterial() = default;

	CompiledMaterial(const CompiledMaterial&) = delete;
	CompiledMaterial(CompiledMaterial&&) = delete;
	void operator=(const CompiledMaterial&) = delete;
	void operator=(CompiledMaterial&&) = delete;

	virtual void use_shader(const RenderContext&) = 0;
	virtual void set_uniforms(const RenderContext&, const core::CompiledCamera&, const std::optional<m4>&) = 0;
	virtual void bind_textures(const RenderContext&, State* states, Assets* assets) = 0;
	virtual void apply_lights(
		const RenderContext&, const Lights& lights, const RenderSettings& settings, State* states, Assets* assets
	) = 0;

	[[nodiscard]] virtual bool is_transparent() const = 0;
};

/// A unlit (or fully lit) material, not affected by light.
struct UnlitCompiledMaterial : CompiledMaterial
{
	const LoadedShader_Unlit_Container* shader_container;
	Rgb color = colors::white;
	float alpha = 1.0f;
	std::shared_ptr<Texture2d> texture;

	explicit UnlitCompiledMaterial(const ShaderResource& resource);
	void use_shader(const RenderContext&) override;
	void set_uniforms(const RenderContext&, const core::CompiledCamera&, const std::optional<m4>&) override;
	void bind_textures(const RenderContext&, State* states, Assets* assets) override;
	void apply_lights(
		const RenderContext&, const Lights& lights, const RenderSettings& settings, State* states, Assets* assets
	) override;

	[[nodiscard]] bool is_transparent() const override;
};

/// A material affected by light.
struct DefaultCompiledMaterial : CompiledMaterial
{
	const LoadedShader_Default_Container* shader_container = nullptr;
	Rgb color = colors::white;
	float alpha = 1.0f;

	Rgb ambient_tint = colors::white;
	Rgb specular_color = colors::white;
	float shininess = 32.0f;
	float emissive_factor = 0.0f;

	std::shared_ptr<Texture2d> diffuse;
	std::shared_ptr<Texture2d> specular;
	std::shared_ptr<Texture2d> emissive;

	explicit DefaultCompiledMaterial(const ShaderResource& resource);
	void use_shader(const RenderContext&) override;
	void set_uniforms(const RenderContext&, const core::CompiledCamera&, const std::optional<m4>&) override;
	void bind_textures(const RenderContext&, State* states, Assets* assets) override;
	void apply_lights(
		const RenderContext&, const Lights& lights, const RenderSettings& settings, State* states, Assets* assets
	) override;

	[[nodiscard]] bool is_transparent() const override;
};


v3 vec_from_lin(const Lin_rgb& lin);

/**
 * @}
*/

}  //  namespace eu::render
