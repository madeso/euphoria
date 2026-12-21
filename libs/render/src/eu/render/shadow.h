#pragma once

#include "eu/core/camera.h"

namespace eu::render
{

struct World;
struct DirectionalLight;
struct RenderSettings;

core::CompiledCamera compile_the_shadow_camera(
	const core::Camera& camera,
	const Size& window_size,
	const DirectionalLight& light,
	const RenderSettings& settings,
	const World& world
);
    
}
