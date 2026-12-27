#include "eu/core/camera.h"

#include <cmath>

namespace internal
{
    namespace
    {
        using namespace eu;

        /** Convert from -1..1 to 0..1
         */
        float r01_from_r11(float f)
        {
            return (f + 1.0f) / 2.0f;
        }

        v2 screen_from_clip(const v2& resolution, const v4& clip_pos)
        {
            const auto ndc = clip_pos.to_vec3_persp_div();
            return v2{ r01_from_r11(ndc.x), r01_from_r11(ndc.y) } * resolution;
        }
    }
}

namespace eu::core
{

m4 Camera::Create_Camera_Matrix(const v3& pos, const Q& rot)
{
    return m4::From_Translation(pos) * m4::From(rot);
}

// todo(Gustav): this bit is weird, build a matrix directly and extract the in vector from it is probably better
m4 create_view_from_world_mat(const v3& pos, const CameraVectors& cv)
{
    const auto trans = m4::From_Translation(-pos);
    const auto rot = m4::From(Q::Look_In_Direction(cv.front, kk::up));
	return trans * rot;
}

CompiledCamera compile_camera(const Camera& cam, const Size& window_size)
{
	const float aspect = window_size.height <= 0 ? 1.0f : static_cast<float>(window_size.width) / static_cast<float>(window_size.height);
	const auto clip_from_view = m4::Create_Perspective(cam.fov, aspect, cam.near, cam.far);

    const auto view_from_world = cam.world_from_view.get_inverted();

    const auto clip_from_world = clip_from_view * view_from_world;
	return CompiledCamera{
	    .clip_from_view = clip_from_view,
        .view_from_world = view_from_world,
        .clip_from_world = clip_from_world,
        .world_from_clip = clip_from_world.get_inverted(), 
        .position = cam.world_from_view.get_translation(),
        .in = cam.world_from_view.get_transformed_vec(kk::in)
	};
}

CompiledCamera compile_camera(const OrthoCamera& cam, const Size& window_size)
{
	const float aspect = static_cast<float>(window_size.width) / static_cast<float>(window_size.height);

	const float width = cam.size * aspect;
	const float height = cam.size;

	const auto clip_from_view = m4::Create_Ortho_Lrud(-width/2.0f, width/2.0f, height/2.0f, -height/2.0f, cam.near, cam.far);

	const auto camera_space = create_vectors(cam.rotation);
	const auto view_from_world = create_view_from_world_mat(cam.position, camera_space);

    const auto clip_from_world = clip_from_view * view_from_world;
	return CompiledCamera{
	    .clip_from_view = clip_from_view,
        .view_from_world = view_from_world,
        .clip_from_world = clip_from_world,
        .world_from_clip = clip_from_world.get_inverted(),
        .position = cam.position,
        .in = camera_space.front
	};
}

v2 screen_from_world(const CompiledCamera& cam, const v3& world_pos, const v2& resolution)
{
	const auto clip_pos = cam.clip_from_view * cam.view_from_world * v4(world_pos, 1.0f);
	return internal::screen_from_clip(resolution, clip_pos);
}

}
