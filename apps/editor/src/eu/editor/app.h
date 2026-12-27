#pragma once

#include "editor.h"
#include "filelist.h"
#include "grid.h"
#include "eu/render/canvas.h"
#include "eu/render/state.h"
#include "eu/render/assets.h"
#include "eu/render/renderer.h"
#include "eu/window/time.h"

#include "SDL.h"
#include "eu/core/camera3.editor.h"

#include "eu/editor/keyboardstate.h"
#include "eu/editor/helptexthover.h"

namespace eu::editor
{

enum class AppState
{
    continue_running, exit_failure, exit_ok
};

struct App;

struct EditorCamera3 : public core::EditorCamera3
{
    App* parent = nullptr;

    std::optional<v3>
    raycast
    (
        const nr3& ray
    ) override;
};

struct App
{
    App();
    ~App();

    App(const App&) = delete;
    App(App&&) = delete;
    void operator=(const App&) = delete;
    void operator=(App&&) = delete;

    AppState create();
    AppState iterate();
    AppState on_event(const SDL_Event& ev);
    void destroy();

    void run_demo();

    int window_width = 0;
    int window_height = 0;
    SDL_Window* window = nullptr;
    SDL_GLContextState* gl_context = nullptr;
    bool show_demo_window = true;

    std::unique_ptr<eu::render::State> states;
    std::unique_ptr<eu::render::Render2> render;
    std::unique_ptr<eu::render::Assets> assets;
    std::unique_ptr<render::TextureCache> texture_cache;
    std::unique_ptr<eu::render::Renderer> renderer;
    std::unique_ptr<eu::render::EffectStack> effects;
    std::unique_ptr<eu::window::Time> time;

    // t3d
    // std::shared_ptr<window::Engine> engine;
    // std::shared_ptr<render::ViewportHandler> viewport_handler;
    // std::shared_ptr<render::MaterialShaderCache> material_shader_cache;
    std::unique_ptr<TileLibrary> tile_library;
    std::unique_ptr<render::World> world;
    core::Camera camera;
    std::optional<core::CompiledCamera> compiled_camera;
    std::unique_ptr<Editor> editor;
    bool running = true;
    bool immersive_mode = false;
    Grid grid_data;

    bool environment_window = false;
    bool camera_window = true;
    bool tiles_window = true;
    bool grid_window = true;
    bool lister_window = true;
    bool preference_window = false;

    EditorCamera3 editor_camera;
    bool mmb_down = false;
    bool shift_down = false;
    bool show_gizmo = true;

    HelpTextHover help_hover;
    int help_style = 3;
    FileList pending_files;

    // current keyboard state
    bool state_shift_left = false;
    bool state_shift_right = false;
    bool state_ctrl_left = false;
    bool state_ctrl_right = false;
    bool state_alt_left = false;
    bool state_alt_right = false;

    std::optional<core::MouseBehaviour> current_mouse;
    
    void update_mouse();
    void add_library(const std::string& path);

    void update_grid();
    void draw_grid();

    [[nodiscard]] KeyboardState calculate_keyboard_state() const;

    void focus_selected();

    void on_mouse_movement(const v2& position, const v2& movement, bool forward_mouse);
    void on_key(core::Key key, bool down, bool forward_keyboard);
    void on_mouse_button(core::MouseButton button, bool down, bool forward_mouse);
    void on_mouse_wheel(const SDL_Event& e, bool forward_mouse);

    void process_imgui(bool display_full);

    void on_main_menu();

    void on_lister_window();
    void on_environment_window();
    void on_grid_window();
    void on_camera_window();
    void on_tile_window();
    void on_preference_window();


    void render_viewport();

    void
    guizmo
    (
        bool is_translate, bool global_space,
        bool translate_x, bool translate_y, bool translate_z,
        bool rotate_x, bool rotate_y, bool rotate_z
    );

    void
    show_help(const char* desc) const;
};



}
