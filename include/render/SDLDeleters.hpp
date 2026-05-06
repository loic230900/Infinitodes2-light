#ifndef SDL_DELETERS_HPP
#define SDL_DELETERS_HPP

#include <SDL2/SDL.h>
#include <memory>

struct SDLSurfaceDeleter {
    void operator()(SDL_Surface* s) const { if (s) SDL_FreeSurface(s); }
};
using SDLSurfacePtr = std::unique_ptr<SDL_Surface, SDLSurfaceDeleter>;

#endif
