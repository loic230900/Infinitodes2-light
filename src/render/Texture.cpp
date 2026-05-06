#include "render/Texture.hpp"
#include "render/Renderer.hpp"
#include <SDL2/SDL_image.h>
#include <stdexcept>

void SDLTextureDeleter::operator()(SDL_Texture* t) const {
    if (t) SDL_DestroyTexture(t);
}

Texture::Texture(Renderer& renderer, const std::string& path)
    : texture_(IMG_LoadTexture(renderer.get(), path.c_str()))
{
    if (!texture_) {
        throw std::runtime_error(std::string("IMG_LoadTexture: ") + IMG_GetError());
    }
    // taille lue une fois a la creation, stockee pour le rendu
    SDL_QueryTexture(texture_.get(), nullptr, nullptr, &width_, &height_);
}

SDL_Texture* Texture::get() const { return texture_.get(); }
int Texture::width()  const { return width_;  }
int Texture::height() const { return height_; }
