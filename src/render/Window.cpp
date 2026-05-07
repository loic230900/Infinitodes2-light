#include "render/Window.hpp"
#include <stdexcept>

void SDLWindowDeleter::operator()(SDL_Window* w) const {
    if (w) SDL_DestroyWindow(w);
}

Window::Window(const std::string& title, int width, int height)
    : window_(SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               width, height, SDL_WINDOW_SHOWN)),
      width_(width),
      height_(height) {
    if (!window_) {
        throw std::runtime_error(std::string("SDL_CreateWindow: ") + SDL_GetError());
    }
}

SDL_Window* Window::get() const { return window_.get(); }
int Window::width() const { return width_; }
int Window::height() const { return height_; }
