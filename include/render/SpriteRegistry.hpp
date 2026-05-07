#ifndef SPRITE_REGISTRY_HPP
#define SPRITE_REGISTRY_HPP

#include "world/Tower.hpp"
#include "world/Enemy.hpp"

#include <memory>
#include <unordered_map>

class Renderer;
class Texture;
class TextureManager;

/// @brief Registre des sprites du jeu charges via TextureManager. Sprites en
///        shared_ptr partages avec les entites (Tower/Enemy/Map) pour qu'elles
///        ne dependent pas du cycle de vie du registre.
class SpriteRegistry {
public:
    SpriteRegistry() = default;

    SpriteRegistry(const SpriteRegistry&) = delete;
    SpriteRegistry& operator=(const SpriteRegistry&) = delete;

    /// @brief Charge les 14 sprites (5 tours, 6 ennemis, 3 tuiles).
    /// @throws std::runtime_error si un sprite est manquant.
    void load_all(Renderer& renderer, TextureManager& textures);

    /// @brief shared_ptr nul si type non charge.
    std::shared_ptr<Texture> tower(TowerType type) const;
    std::shared_ptr<Texture> enemy(EnemyType type) const;

    std::shared_ptr<Texture> grass_tile() const { return grass_; }
    std::shared_ptr<Texture> path_tile() const { return path_; }
    std::shared_ptr<Texture> spot_tile() const { return spot_; }

private:
    std::unordered_map<TowerType, std::shared_ptr<Texture>> tower_;
    std::unordered_map<EnemyType, std::shared_ptr<Texture>> enemy_;
    std::shared_ptr<Texture> grass_;
    std::shared_ptr<Texture> path_;
    std::shared_ptr<Texture> spot_;
};

#endif
