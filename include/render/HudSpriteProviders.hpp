#ifndef HUD_SPRITE_PROVIDERS_HPP
#define HUD_SPRITE_PROVIDERS_HPP

#include "world/Tower.hpp"
#include "world/Enemy.hpp"

#include <functional>

class Texture;

/// @brief Lambdas non-proprietaires injectees par Game pour que la HUD
///        recupere un sprite (icones boutons, bestiaire) sans connaitre
///        Game ni SpriteRegistry.
using TowerSpriteFn = std::function<const Texture*(TowerType)>;
using EnemySpriteFn = std::function<const Texture*(EnemyType)>;

#endif
