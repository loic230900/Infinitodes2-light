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

/// @brief wrapper autour de SDL_Renderer
class Renderer {
public:
    /// @brief Cree un renderer accelere attache a une fenetre
    /// @param window Fenetre SDL a laquelle attacher le renderer
    /// @throws std::runtime_error si SDL_CreateRenderer echoue
    explicit Renderer(const Window& window);

    // ressoruce unique: non copiable
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    /// @brief efface l'ecran
    void clear();

    /// @brief Affiche le frame rendu
    void present();

    /// @brief acces au handle brut SDL pour dessiner
    SDL_Renderer* get() const;

private:
    SDLRendererPtr renderer_;
};

#endif 