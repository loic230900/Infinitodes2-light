#include "render/Renderer.hpp"
#include "render/Window.hpp"
#include <stdexcept>

void SDLRendererDeleter::operator()(SDL_Renderer* r) const {
    if (r) SDL_DestroyRenderer(r);
}

Renderer::Renderer(const Window& window)
    : renderer_(SDL_CreateRenderer(window.get(), -1,
                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC)) {
    if (!renderer_) {
        throw std::runtime_error(std::string("SDL_CreateRenderer: ") + SDL_GetError());
    }
}

void Renderer::clear() {
    SDL_SetRenderDrawColor(renderer_.get(), 30, 30, 30, 255);
    SDL_RenderClear(renderer_.get());
}

void Renderer::present() {
    SDL_RenderPresent(renderer_.get());
}

SDL_Renderer* Renderer::get() const {
    return renderer_.get();
}
