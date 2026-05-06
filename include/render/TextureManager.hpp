#ifndef TEXTURE_MANAGER_HPP
#define TEXTURE_MANAGER_HPP

#include "render/Texture.hpp"
#include <memory>
#include <string>
#include <unordered_map>

class Renderer;

/// @brief Cache de textures: un meme chemin ne charge qu'une fois
///        Les entites du jeu recoivent un shared_ptr<Texture> partage
class TextureManager {
public:
    TextureManager() = default;

    /// @brief non copiable : le cache possede ses entrees, on ne veut pas les dupliquer
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    /// @brief Retourne la texture associee au chemin, la charge au premier appel
    /// @param renderer Renderer attache (transmis a Texture a la premiere charge)
    /// @param path Chemin vers le fichier image, sert aussi de cle de cache
    /// @throws std::runtime_error si la charge echoue (propage Texture::Texture)
    std::shared_ptr<Texture> load(Renderer& renderer, const std::string& path);

    /// @brief Nombre d'entrees dans le cache, utile pour les tests
    std::size_t size() const;

private:
    std::unordered_map<std::string, std::shared_ptr<Texture>> cache_;
};

#endif
