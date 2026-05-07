#ifndef SPRITE_REGISTRY_HPP
#define SPRITE_REGISTRY_HPP

#include "world/Tower.hpp"
#include "world/Enemy.hpp"

#include <memory>
#include <unordered_map>

class Renderer;
class Texture;
class TextureManager;

/// @brief Registre des sprites du jeu, charges depuis le disque via le
///        cache TextureManager. Une seule instance, possedee par Game.
///        Toute la lecture est const : les hooks et la HUD se contentent
///        d'observer. Sprites partages en shared_ptr car les entites
///        (Tower, Enemy, Map) tiennent leur propre reference pour ne
///        pas dependre du cycle de vie du registre.
class SpriteRegistry {
public:
    SpriteRegistry() = default;

    SpriteRegistry(const SpriteRegistry&) = delete;
    SpriteRegistry& operator=(const SpriteRegistry&) = delete;

    /// @brief Charge les 14 sprites (5 tours, 6 ennemis, 3 tuiles)
    ///        a partir des chemins assets/sprites/*.png. A appeler
    ///        une seule fois, apres construction du Renderer.
    /// @throws std::runtime_error si un sprite est manquant (propage Texture)
    void load_all(Renderer& renderer, TextureManager& textures);

    /// @brief Sprite de tour, ou shared_ptr nul si type non charge.
    std::shared_ptr<Texture> tower(TowerType type) const;

    /// @brief Sprite d'ennemi, ou shared_ptr nul si type non charge.
    std::shared_ptr<Texture> enemy(EnemyType type) const;

    std::shared_ptr<Texture> grass_tile() const { return grass_; }
    std::shared_ptr<Texture> path_tile()  const { return path_;  }
    std::shared_ptr<Texture> spot_tile()  const { return spot_;  }

private:
    std::unordered_map<TowerType, std::shared_ptr<Texture>> tower_;
    std::unordered_map<EnemyType, std::shared_ptr<Texture>> enemy_;
    std::shared_ptr<Texture> grass_;
    std::shared_ptr<Texture> path_;
    std::shared_ptr<Texture> spot_;
};

#endif
