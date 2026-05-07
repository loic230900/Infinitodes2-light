#ifndef WINDOW_HPP
#define WINDOW_HPP

#include <SDL2/SDL.h>
#include <memory>
#include <string>

struct SDLWindowDeleter {
    void operator()(SDL_Window* w) const;
};

using SDLWindowPtr = std::unique_ptr<SDL_Window, SDLWindowDeleter>;

/// @brief Wrapper RAII autour de SDL_Window.
class Window {
public:
    /// @brief Fenetre centree.
    /// @throws std::runtime_error si SDL_CreateWindow echoue.
    explicit Window(const std::string& title, int width, int height);

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    SDL_Window* get() const;
    int width() const;
    int height() const;

private:
    SDLWindowPtr window_;
    int width_;
    int height_;
};

#endif
