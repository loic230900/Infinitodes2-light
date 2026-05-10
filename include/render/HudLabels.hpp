#ifndef HUD_LABELS_HPP
#define HUD_LABELS_HPP

#include "world/Enemy.hpp"
#include "world/Modifier.hpp"
#include "world/Tower.hpp"

#include <sstream>
#include <string>

/// @brief Libelles d'affichage et formatters numeriques partages par les
///        sous-modules de la HUD. Header-only, fonctions inline.
namespace hud {

inline std::string tower_label(TowerType t) {
    switch (t) {
        case TowerType::Basic: return "Basic";
        case TowerType::Sniper: return "Sniper";
        case TowerType::Cannon: return "Cannon";
        case TowerType::Freezing: return "Freezing";
        case TowerType::Antiair: return "Antiair";
    }
    return "?";
}

inline std::string modifier_label(ModifierType t) {
    switch (t) {
        case ModifierType::Damage: return "Boost Degats";
        case ModifierType::Range: return "Boost Portee";
        case ModifierType::AttackSpeed: return "Boost Cadence";
    }
    return "?";
}

inline std::string enemy_label(EnemyType t) {
    switch (t) {
        case EnemyType::Regular: return "Regular";
        case EnemyType::Fast: return "Fast";
        case EnemyType::Strong: return "Strong";
        case EnemyType::Armored: return "Armored";
        case EnemyType::Heli: return "Heli";
        case EnemyType::Jet: return "Jet";
    }
    return "?";
}

// entier arrondi pour dmg/portee/vitesse projectile
inline std::string fmt_int(float v) {
    return std::to_string(static_cast<int>(v + 0.5f));
}

// 1 decimale pour les cadences de tir
inline std::string fmt_rate(float v) {
    std::ostringstream o;
    o.precision(1);
    o << std::fixed << v;
    return o.str();
}

} // namespace hud

#endif
