#ifndef HUD_ACTIONS_HPP
#define HUD_ACTIONS_HPP

#include "world/Modifier.hpp"
#include "world/Tower.hpp"

#include <functional>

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

#endif
