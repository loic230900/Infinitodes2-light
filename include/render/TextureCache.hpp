#ifndef TEXTURE_CACHE_HPP
#define TEXTURE_CACHE_HPP

#include "render/Texture.hpp"
#include <memory>
#include <string>
#include <unordered_map>

class Renderer;

/// @brief Cache de textures : un meme chemin ne charge qu'une fois. Les
///        entites du jeu recoivent un shared_ptr<Texture> partage.
class TextureCache {
public:
    TextureCache() = default;

    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;

    /// @brief Charge au premier appel, sert le cache ensuite.
    /// @throws std::runtime_error si la charge echoue.
    std::shared_ptr<Texture> load(Renderer& renderer, const std::string& path);

    std::size_t size() const;

private:
    std::unordered_map<std::string, std::shared_ptr<Texture>> cache_;
};

#endif
