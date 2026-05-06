#include "render/TextureManager.hpp"
#include "render/Renderer.hpp"

std::shared_ptr<Texture> TextureManager::load(Renderer& renderer, const std::string& path) {
    auto it = cache_.find(path);
    if (it != cache_.end()) return it->second;

    auto texture = std::make_shared<Texture>(renderer, path);
    cache_.emplace(path, texture);
    return texture;
}

std::size_t TextureManager::size() const { return cache_.size(); }
