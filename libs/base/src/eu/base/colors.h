#pragma once

#include "eu/base/angle.h"
#include "eu/base/vec3.h"

// todo(Gustav): split into 2 headers, one color (rgb + linear) and one extra

namespace eu
{

/// Represents color in gamma (non-linear) space (aka sRGB).
/// @see Lin_rgb
struct Rgb
{
	float r;
	float g;
	float b;

	constexpr Rgb(float red, float green, float blue)
		: r(red)
		, g(green)
		, b(blue)
	{}
};

/// Represents a linear sRGB color.
/// @see Rgb
struct Lin_rgb
{
    float r; float g; float b;
};

/// Represents a color in the OKhsv color space
struct OkHsv
{
	An hue;
	float saturation;
	float value;
};

/// Represents a color in the OKhsl color space
struct OkHsl
{
	An hue;
	float saturation;
	float lightness;
};

/// Represents a color in the sRGB color space.
struct Hsl
{
	An hue;
	float saturation;
	float lightness;
};

/// Represents a color in the OKlch color space.
struct OkLch
{
	float l;
	float c;
	An h;
};

/// Represents a color in the OKlab color space.
struct OkLab
{
	float l;
	float a;
	float b;
};

/// Represents a color with an alpha component. The color is stored in gamma (non-linear) space (aka sRGB).
struct Color
{
    Rgb rgb;
    float alpha;

    constexpr Color(const Rgb& a_rgb, float a_alpha = 1.0f)
        : rgb(a_rgb)
        , alpha(a_alpha)
    {
    }
};

// linear-space gamma-space
// todo(Gustav): should the functions that take gamma still be used?
float linear_from_srgb(float value, float gamma);
Lin_rgb linear_from_srgb(const Rgb& value, float gamma);

float linear_from_srgb(float value);
Lin_rgb linear_from_srgb(const Rgb& value);

float srgb_from_linear(float value);
Rgb srgb_from_linear(const Lin_rgb& value);


// oklab & oklch
// from: https://bottosson.github.io/posts/oklab/
OkLab oklab_from_linear(const Lin_rgb& c);
Lin_rgb linear_from_oklab(const OkLab& c);
OkLch oklch_from_oklab(const OkLab& c);
OkLab oklab_from_oklch(const OkLch& c);


// gammut clipping functions from https://bottosson.github.io/posts/gamutclipping/
Lin_rgb gamut_clip_preserve_chroma(const Lin_rgb& rgb);
Lin_rgb gamut_clip_project_to_0_5(const Lin_rgb& rgb);
Lin_rgb gamut_clip_project_to_l_cusp(const Lin_rgb& rgb);
Lin_rgb gamut_clip_adaptive_l0_0_5(const Lin_rgb& rgb, float alpha = 0.05f);
Lin_rgb gamut_clip_adaptive_l0_l_cusp(const Lin_rgb& rgb, float alpha = 0.05f);




Rgb srgb_from_okhsv(const OkHsv& hsv);
OkHsv okhsv_from_srgb(const Rgb& rgb);

Rgb srgb_from_okhsl(const OkHsl& hsl);
OkHsl okhsl_from_srgb(const Rgb& rgb);

// srgb from hsl (not ok hsl)
Rgb srgb_from_hsl(const Hsl& hsl);

Lin_rgb keep_within(Lin_rgb c);

}

namespace eu::hues
{
// https://tympanus.net/codrops/css_reference/hsl/
constexpr eu::An red = An::from_degrees(0.0f);
constexpr eu::An orange = An::from_degrees(30.0f);
constexpr eu::An yellow = An::from_degrees(60.0f);
constexpr eu::An green = An::from_degrees(120.0f);
constexpr eu::An cyan = An::from_degrees(180.0f);
constexpr eu::An blue = An::from_degrees(240.0f);
constexpr eu::An magenta = An::from_degrees(300.0f);
}

namespace eu::colors
{

/// helper function to create a rgb color with code similar to css causing some editors to display a color box
constexpr eu::Rgb rgb(int r, int g, int b)
{
	return {static_cast<float>(r) / 255.0f, static_cast<float>(g) / 255.0f, static_cast<float>(b) / 255.0f};
}

/// helper function to create a hsl color with code similar to css causing some editors to display a color box
constexpr Hsl hsl(int deg, float s, float l)
{
	return {.hue = An::from_degrees(static_cast<float>(deg)), .saturation = s / 100.0f, .lightness = l / 100.0f};
}

constexpr auto white = rgb(255, 255, 255);
constexpr auto black = rgb(0, 0, 0);

constexpr auto hot_pink = rgb(255, 105, 180);

// https://www.nature.com/articles/nmeth.1618
constexpr eu::Rgb orange = rgb(230, 159, 0);
constexpr eu::Rgb blue_sky = rgb(86, 180, 233);
constexpr eu::Rgb green_bluish = rgb(0, 158, 115);
constexpr eu::Rgb yellow = rgb(240, 228, 66);
constexpr eu::Rgb blue = rgb(0, 114, 178);
constexpr eu::Rgb red_vermillion = rgb(213, 94, 0);
constexpr eu::Rgb purple_redish = rgb(204, 121, 167);

// initially based on http://alumni.media.mit.edu/~wad/color/palette.html
// pure- colors are values directly from wikipedia

constexpr auto light_gray = rgb(160, 160, 160);
constexpr auto gray = rgb(127, 127, 127);
constexpr auto dark_gray = rgb(87, 87, 87);
// constexpr auto red = rgb(173, 35, 35);
// constexpr auto pure_red = rgb(255, 0, 0);
// constexpr auto blue = rgb(42, 75, 215);
// constexpr auto pure_blue = rgb(0, 0, 255);
// constexpr auto light_blue = rgb(157, 175, 255);
// constexpr auto normal_blue = rgb(127, 127, 255);
// constexpr auto cornflower_blue = rgb(100, 149, 237);
// constexpr auto green = rgb(29, 105, 20);
// constexpr auto pure_green = rgb(0, 255, 0);
// constexpr auto light_green = rgb(129, 197, 122);
// constexpr auto yellow = rgb(255, 238, 51);
// constexpr auto pure_yellow = rgb(255, 255, 0);
// constexpr auto orange = rgb(255, 146, 51);
// constexpr auto pure_orange = rgb(255, 127, 0);
// constexpr auto brown = rgb(129, 74, 25);
// constexpr auto pure_brown = rgb(250, 75, 0);
// constexpr auto purple = rgb(129, 38, 192);
// constexpr auto pure_purple = rgb(128, 0, 128);
// constexpr auto pink = rgb(255, 205, 243);
// constexpr auto pure_pink = rgb(255, 192, 203);
// constexpr auto pure_beige = rgb(245, 245, 220);
// constexpr auto tan = rgb(233, 222, 187);
// constexpr auto pure_tan = rgb(210, 180, 140);
// constexpr auto cyan = rgb(41, 208, 208);
// constexpr auto pure_cyan = rgb(0, 255, 255);

}  //  namespace eu::colors
