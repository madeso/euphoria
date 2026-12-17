// todo(Gustav): look into glad support
#define SDL_FUNCTION_POINTER_IS_VOID_POINTER

#include "SDL.h"

#include <cassert>
#include <string>

#include "eu/editor/app.h"

#include "eu/render/enable_high_performance_graphics.h"


#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

ENABLE_HIGH_PERFORMANCE_GRAPHICS

using namespace eu;
using namespace eu::editor;

namespace
{
    namespace internal
    {

        // binding
        SDL_AppResult to_sdl_result(AppState state)
        {
            switch (state)
            {
            case AppState::continue_running: return SDL_APP_CONTINUE;
            case AppState::exit_failure: return SDL_APP_FAILURE;
            case AppState::exit_ok: return SDL_APP_SUCCESS;
            }

            return SDL_APP_FAILURE;
        }
    }
}

SDL_AppResult SDL_AppInit(void** out_app, int, char**)
{
    auto* app = new App();
    const auto create_result = app->create();
    if (create_result == eu::editor::AppState::continue_running)
    {
        *out_app = app;
        return SDL_APP_CONTINUE;
    }

    delete app;
    return internal::to_sdl_result(create_result);
}

SDL_AppResult SDL_AppIterate(void* app_arg)
{
    auto* app = static_cast<App*>(app_arg);
    const auto result = app->iterate();
    return internal::to_sdl_result(result);
}

SDL_AppResult SDL_AppEvent(void* app_arg, SDL_Event* ev)
{
    auto* app = static_cast<App*>(app_arg);
    const auto result = app->on_event(*ev);
    return internal::to_sdl_result(result);
}

void SDL_AppQuit(void* app_arg, SDL_AppResult result)
{
    if (result == SDL_APP_FAILURE)
    {
        LOG_ERR("App crashed :(");
    }

    const auto* app = static_cast<App*>(app_arg);
    delete app;
    app = nullptr;
}
