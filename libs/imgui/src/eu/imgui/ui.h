#pragma once

#include "dear_imgui/imgui.h"

namespace eu::render
{
struct FrameBuffer;
}


namespace eu::core
{
    struct SCurve;
}

namespace eu::imgui
{

    /// Represents the GUI state for an S-curve.
    struct SCurveGuiState
    {
        ImVec2 drag = { 0.5f, 0.5f };	 ///< the gui data

        SCurveGuiState() = default;
        SCurveGuiState(float x, float y);

        static constexpr std::size_t num_points = 21;  ///< number of points to draw, more points means smoother curve, but more expensive
        std::array<ImVec2, num_points> point_cache;
    };

    enum class FlipX
    {
        no, yes
    };


struct ImguiShaderProgram
{
	unsigned int program_handle = 0;
	int texture_attrib = 0;
	int projection_attrib = 0;
};

struct ImguiShaderCache
{
	ImguiShaderCache();
	~ImguiShaderCache();

	ImguiShaderCache(const ImguiShaderCache&) = delete;
	ImguiShaderCache(ImguiShaderCache&&) = delete;
	ImguiShaderCache& operator=(const ImguiShaderCache&) = delete;
	ImguiShaderCache& operator=(ImguiShaderCache&&) = delete;

	ImguiShaderProgram linear_to_gamma_shader;
	ImguiShaderProgram depth_ortho_shader;
};

enum class ImageShader
{
	none,
	tonemap_and_gamma,
	depth_ortho
};

void setup_colors();

enum class ButtonStyle
{
    secondary, primary, danger, toolbar
};

bool button(const char* label, ButtonStyle style = ButtonStyle::secondary, const std::optional<ImVec2>& button_size = std::nullopt);
bool centered_button(const char* label, ButtonStyle style = ButtonStyle::secondary, const std::optional<ImVec2>& button_size = std::nullopt);

bool toggle(const char* label, bool down, const std::optional<ImVec2>& button_size = std::nullopt);
bool toggle(const char* label, bool* state, const std::optional<ImVec2>& button_size = std::nullopt);

bool header(const char* label, bool* closeable = nullptr);

void begin_disabled(bool enabled);
void end_disabled();

enum class ProgressSize
{
    normal, small
};
void progress(const char* title, std::optional<float> percentage, ProgressSize size = ProgressSize::normal);

struct PropTable
{
    PropTable(const PropTable&) = delete;
    void operator=(const PropTable&) = delete;
    void operator=(const PropTable&&) = delete;

    PropTable(PropTable&& r) noexcept;

    constexpr operator bool() const { return started; }

    static PropTable Begin(const char* label = "properties");
    ~PropTable();
    
    bool check(const char* label, bool* v) const;
    bool slider(const char* label, float* v, float min, float max) const;
    bool slider(const char* label, float* v) const;
    void text(const char* label, const std::string& str) const;
    bool edit(const char* label, std::string* str) const;

    void display(const char* label, bool b) const;
    void readonly(const char* label, const std::string& text) const;
    void readonly(const char* label, const v3& v) const;
    void readonly(const char* label, const Ypr& y) const;
    bool color(const char* label, Rgb* color) const;
    bool simple_gamma_slider(const char* label, float* gamma, float curve = 1.5f, float min_gamma = 1.6f, float max_gamma = 2.8f) const;
    bool drag(const char* label, v3* drag, float reset_value = 0.0f) const;
    bool drag(const char* label, Ypr* drag) const;
    bool drag(const char* label, Rui* drag) const;
    bool drag(const char* label, float* drag, float speed = 1.0f) const;
    bool drag(const char* label, int* drag) const;
    void transform(const m4& m) const;
    bool transform(m4* m) const;
    bool scurve(const char* label, core::SCurve* scurve, SCurveGuiState* gui, FlipX flip_x, const ImVec2& requested_widget_size = ImVec2{ 100, 100 }) const;

    void image(const char* label, const render::FrameBuffer& img, ImguiShaderCache* cache, ImageShader shader) const;
private:
    bool started;

    PropTable() = default;
    explicit PropTable(bool b);
};

enum class Corner
{
    top_left = 0,
    top_right = 1,
    bottom_left = 2,
    bottom_right = 3,
    center = 4
};


bool
begin_fixed_overlay
(
    Corner corner,
    const std::string& title,
    float distance = 10.0f,
    float distance_y = -1.0f
);



bool
imgui_angle_slider
(
    const char* name,
    An* angle,
    const An& mindeg,
    const An& maxdeg
);


bool
imgui_angle_slider
(
    const char* name,
    An* angle
);

template<typename T>
bool imgui_combo
(
    const char* label,
    T* data,
    std::vector<std::pair<const char*, T>> values
)
{
    const auto found = std::find_if
    (
        values.begin(), values.end(),
        [data](const std::pair<const char*, T>& p)
        {
            return p.
                second == *data;
        }
    );

    const char* preview_value = found != values.end() ? found->first : "";

    bool was_changed = false;

    if (ImGui::BeginCombo(label, preview_value))
    {
        for (const auto& v : values)
        {
            if (ImGui::Selectable(v.first, v.second == *data))
            {
                *data = v.second;
                was_changed = true;
            }
        }
        ImGui::EndCombo();
    }

    return was_changed;
}

}
