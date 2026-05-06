#ifndef TEXTURE_HPP
#define TEXTURE_HPP

#include <SDL2/SDL.h>
#include <memory>
#include <string>

class Renderer;

/// @brief Functor deleter pour SDL_Texture (unique_ptr custom delete, appelle SDL_DestroyTexture)
struct SDLTextureDeleter {
    void operator()(SDL_Texture* t) const;
};

/// @brief Alias pour smart_ptr
using SDLTexturePtr = std::unique_ptr<SDL_Texture, SDLTextureDeleter>;

/// @brief Wrapper autour de SDL_Texture charge depuis un fichier image
class Texture {
public:
    /// @brief Charge une image depuis le disque via SDL_image
    /// @param renderer Renderer attache (necessaire pour creer la texture)
    /// @param path Chemin vers le fichier image
    /// @throws std::runtime_error si IMG_LoadTexture echoue
    Texture(Renderer& renderer, const std::string& path);

    // ressource unique: non copiable
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    /// @brief acces au handle brut SDL pour le rendu
    SDL_Texture* get() const;

    int width()  const;
    int height() const;

private:
    SDLTexturePtr texture_;
    int width_  = 0;
    int height_ = 0;
};

#endif
