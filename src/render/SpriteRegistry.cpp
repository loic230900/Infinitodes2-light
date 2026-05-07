#include "render/SpriteRegistry.hpp"
#include "render/TextureManager.hpp"
#include "render/Texture.hpp"

void SpriteRegistry::load_all(Renderer& renderer, TextureManager& textures) {
    tower_[TowerType::Basic]    = textures.load(renderer, "assets/sprites/tower_basic.png");
    tower_[TowerType::Sniper]   = textures.load(renderer, "assets/sprites/tower_sniper.png");
    tower_[TowerType::Cannon]   = textures.load(renderer, "assets/sprites/tower_cannon.png");
    tower_[TowerType::Freezing] = textures.load(renderer, "assets/sprites/tower_freezing.png");
    tower_[TowerType::Antiair]  = textures.load(renderer, "assets/sprites/tower_antiair.png");

    enemy_[EnemyType::Regular] = textures.load(renderer, "assets/sprites/enemy_regular.png");
    enemy_[EnemyType::Fast]    = textures.load(renderer, "assets/sprites/enemy_fast.png");
    enemy_[EnemyType::Strong]  = textures.load(renderer, "assets/sprites/enemy_strong.png");
    enemy_[EnemyType::Armored] = textures.load(renderer, "assets/sprites/enemy_armored.png");
    enemy_[EnemyType::Heli]    = textures.load(renderer, "assets/sprites/enemy_heli.png");
    enemy_[EnemyType::Jet]     = textures.load(renderer, "assets/sprites/enemy_jet.png");

    grass_ = textures.load(renderer, "assets/sprites/tile_grass.png");
    path_  = textures.load(renderer, "assets/sprites/tile_path.png");
    spot_  = textures.load(renderer, "assets/sprites/tile_spot.png");
}

std::shared_ptr<Texture> SpriteRegistry::tower(TowerType type) const {
    auto it = tower_.find(type);
    return (it == tower_.end()) ? nullptr : it->second;
}

std::shared_ptr<Texture> SpriteRegistry::enemy(EnemyType type) const {
    auto it = enemy_.find(type);
    return (it == enemy_.end()) ? nullptr : it->second;
}
