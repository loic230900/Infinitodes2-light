#ifndef WINDOW_HPP
#define WINDOW_HPP

#include <SDL2/SDL.h>
#include <memory>
#include <string>

/// @brief Functor deleter pour SDL_Window (unique_ptr custom delete, appelle SDL_DestroyWindow)
struct SDLWindowDeleter {
    void operator()(SDL_Window* w) const;
};

using SDLWindowPtr = std::unique_ptr<SDL_Window, SDLWindowDeleter>;

/// @brief Wrapper RAII autour de SDL_Window
class Window{
public:
    /// @brief Cree une fenetre SDL centree
    /// @param title Titre affiche dans la barre de la fenetre
    /// @param width Largeur en pixels
    /// @param height Hauteur en pixels
    /// @throws std::runtime_error si SDL_CreateWindow echoue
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
