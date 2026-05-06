#ifndef HUD_ACTIONS_HPP
#define HUD_ACTIONS_HPP

#include "world/Modifier.hpp"
#include "world/Tower.hpp"

#include <functional>

/// @brief Callbacks que la HUD declenche sur clic. Chacun est optionnel
///        (vide = bouton present mais inactif). Permet de partager la
///        meme HUD entre plusieurs Scenes : PlayingScene branche tout,
///        une future EditorScene pourrait ne brancher que place_tower.
struct HudActions {
    std::function<void(TowerType)>     place_tower;
    std::function<void()>              upgrade_tower;
    std::function<void(ModifierType)>  start_place_modifier;
    std::function<void()>              restart;
    std::function<void()>              next_level;
};

#endif
