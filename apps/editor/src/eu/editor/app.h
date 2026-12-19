#pragma once

#include "eu/render/canvas.h"
#include "eu/render/state.h"
#include "eu/render/assets.h"
#include "eu/render/renderer.h"
#include "eu/window/time.h"

#include "SDL.h"

namespace eu::editor
{

enum class AppState
{
    continue_running, exit_failure, exit_ok
};

struct App
{
    App() = default;
    ~App();

    App(const App&) = delete;
    App(App&&) = delete;
    void operator=(const App&) = delete;
    void operator=(App&&) = delete;

    AppState create();
    AppState iterate();
    AppState on_event(const SDL_Event& ev);
    void destroy();

    int window_width = 0;
    int window_height = 0;
    SDL_Window* window = nullptr;
    SDL_GLContextState* gl_context = nullptr;
    bool show_demo_window = true;

    std::unique_ptr<eu::render::State> states;
    std::unique_ptr<eu::render::Render2> render;
    std::unique_ptr<eu::render::Assets> assets;
    std::unique_ptr<eu::render::Renderer> renderer;
    std::unique_ptr<eu::render::World> render_world;
    std::unique_ptr<eu::render::EffectStack> effects;
    std::unique_ptr<eu::window::Time> time;
};



}
