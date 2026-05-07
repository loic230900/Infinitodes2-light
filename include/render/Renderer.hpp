#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <SDL2/SDL.h>
#include <memory>

class Window;

/// @brief Functor deleter pour SDL_Renderer
struct SDLRendererDeleter {
    void operator()(SDL_Renderer* r) const;
};

using SDLRendererPtr = std::unique_ptr<SDL_Renderer, SDLRendererDeleter>;

/// @brief Wrapper RAII autour de SDL_Renderer
class Renderer {
public:
    /// @brief Cree un renderer accelere attache a une fenetre
    /// @param window Fenetre SDL a laquelle attacher le renderer
    /// @throws std::runtime_error si SDL_CreateRenderer echoue
    explicit Renderer(const Window& window);

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void clear();
    void present();
    SDL_Renderer* get() const;

private:
    SDLRendererPtr renderer_;
};

#endif
