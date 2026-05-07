#ifndef HUD_SPRITE_PROVIDERS_HPP
#define HUD_SPRITE_PROVIDERS_HPP

#include "world/Tower.hpp"
#include "world/Enemy.hpp"

#include <functional>

class Texture;

/// @brief Lambdas non-proprietaires que la HUD utilise pour recuperer
///        un sprite a afficher (icones de boutons, bestiaire). Game injecte
///        ces lambdas via SpriteRegistry, ce qui evite a la HUD de connaitre
///        Game ou SpriteRegistry directement.
using TowerSpriteFn = std::function<const Texture*(TowerType)>;
using EnemySpriteFn = std::function<const Texture*(EnemyType)>;

#endif
