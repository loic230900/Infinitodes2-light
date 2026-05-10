#ifndef HUD_ACTIONS_HPP
#define HUD_ACTIONS_HPP

#include "world/Enemy.hpp"
#include "world/Modifier.hpp"
#include "world/Tower.hpp"

#include <functional>

class Texture;

/// @brief Callbacks declenches par la HUD sur clic. Chacun optionnel
///        (vide = bouton inactif). Permet de partager la meme HUD entre
///        plusieurs Scenes en ne branchant que ce qui est pertinent.
struct HudActions {
    std::function<void(TowerType)> place_tower;
    std::function<void()> upgrade_tower;
    std::function<void(ModifierType)> start_place_modifier;
    std::function<void()> restart;
    std::function<void()> next_level;
};

/// @brief Lambdas non-proprietaires injectees par Game pour que la HUD
///        recupere un sprite (icones boutons, bestiaire) sans connaitre
///        Game ni SpriteRegistry.
using TowerSpriteFn = std::function<const Texture*(TowerType)>;
using EnemySpriteFn = std::function<const Texture*(EnemyType)>;

#endif
