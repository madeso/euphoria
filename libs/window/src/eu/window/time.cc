#include "eu/window/time.h"

#include "SDL.h"

namespace eu::window
{

Time::Time()
    : now(SDL_GetPerformanceCounter())
    , last(0)
{
}


float Time::calculate()
{
    last = now;
    now = SDL_GetPerformanceCounter();

    const auto diff = static_cast<float>(now - last);
    const auto pfc = static_cast<float>(SDL_GetPerformanceFrequency());
    return diff / pfc;
}
}
