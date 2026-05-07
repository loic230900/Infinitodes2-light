#ifndef PARTIE_HPP
#define PARTIE_HPP

#include "world/Map.hpp"
#include "world/Enemy.hpp"
#include "world/Tower.hpp"
#include "world/Projectile.hpp"
#include "world/Modifier.hpp"
#include "world/Wave.hpp"
#include "Vec2.hpp"
#include "world/EntityList.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/// @brief Une partie en cours : entites, argent, vies, etat, actions joueur.
///        Pas de SDL : la simulation tourne sans fenetre et se teste seule.
///        Sprites, font de label, notifications HUD et changements d'etat
///        sont injectes par Game via les hooks.
class Partie {
public:
    /// @brief Playing : gameplay normal. Victory/Defeat : gele, seuls R/N actifs.
    enum class State { Playing, Victory, Defeat };

    /// @brief Game y rebinde les sprites de tuiles apres (re)chargement.
    using LevelLoadedHook = std::function<void(Map&)>;
    /// @brief Game y branche le sprite de l'ennemi spawne (vague ou split).
    using EnemyAddedHook = std::function<void(Enemy&)>;
    /// @brief Game y branche sprite et font de label.
    using TowerAddedHook = std::function<void(Tower&)>;
    /// @brief Game le branche sur HUD::push_notification.
    using NotificationHook = std::function<void(const std::string&)>;
    /// @brief Game y swap la Scene (Playing <-> Victory/Defeat).
    using StateChangedHook = std::function<void(State)>;

    /// @brief Two-phase init : ne charge pas de niveau. Brancher les hooks
    ///        puis appeler start(). level_paths pilote "Niveau suivant".
    explicit Partie(std::vector<std::string> level_paths,
                    int starting_money, int starting_lives);

    Partie(const Partie&) = delete;
    Partie& operator=(const Partie&) = delete;

    void set_level_loaded_hook(LevelLoadedHook h);
    void set_enemy_added_hook(EnemyAddedHook h);
    void set_tower_added_hook(TowerAddedHook h);
    void set_notification_hook(NotificationHook h);
    void set_state_changed_hook(StateChangedHook h);

    /// @brief Charge le 1er niveau. A appeler apres avoir branche les hooks.
    void start();

    /// @brief No-op si paused() ou state() != Playing.
    void update(float delta);

    void try_place_tower(TowerType type);
    void try_upgrade_tower();
    void try_start_placing_modifier(ModifierType type);

    /// @brief world_pos en repere map (translate du TOPBAR par Game).
    ///        Quitte le mode placement quoi qu'il arrive.
    void try_place_modifier_at(Vec2 world_pos);

    void cancel_placing_modifier();
    void try_restart_current();
    void try_load_next_level();
    void call_next_wave();
    void toggle_pause();

    /// @brief Rejet si aucun spot proche.
    void select_spot_at_world(Vec2 world_pos);
    void select_next_spot();
    void select_prev_spot();

    int money() const { return money_; }
    int lives() const { return lives_; }
    bool paused() const { return paused_; }
    State state() const { return state_; }
    std::size_t selected_spot_index() const { return selected_spot_; }
    bool has_next_level() const;
    std::optional<ModifierType> placing_modifier() const { return placing_modifier_; }

    /// @brief cost_of(type) * (1 + nb_deja_poses_de_ce_type).
    int next_modifier_cost(ModifierType type) const;

    const Map& map() const { return *map_; }
    const WaveManager& wave_manager() const { return *wave_manager_; }
    const std::vector<std::unique_ptr<Tower>>& towers() const { return towers_.raw(); }
    const std::vector<std::unique_ptr<Enemy>>& enemies() const { return enemies_.raw(); }
    const std::vector<std::unique_ptr<Projectile>>& projectiles() const { return projectiles_.raw(); }
    const std::vector<std::unique_ptr<Modifier>>& modifiers() const { return modifiers_.raw(); }

    /// @brief Non-proprietaire ; nullptr si le spot n'a pas de tour.
    const Tower* tower_at_spot(std::size_t spot_index) const;

private:
    void restart(std::size_t level_index);
    void notify(const std::string& msg) const;
    void rebind_enemies();
    /// @brief Centralise l'ecriture de state_ : declenche le hook si change.
    void set_state(State s);

    int starting_money_;
    int starting_lives_;
    std::vector<std::string> level_paths_;
    std::size_t current_level_ = 0;

    std::unique_ptr<Map> map_;
    std::unique_ptr<WaveManager> wave_manager_;

    EntityList<Tower> towers_;
    EntityList<Enemy> enemies_;
    EntityList<Projectile> projectiles_;
    EntityList<Modifier> modifiers_;
    std::optional<ModifierType> placing_modifier_;

    std::size_t selected_spot_ = 0;
    int money_ = 0;
    int lives_ = 0;
    bool paused_ = false;
    State state_ = State::Playing;

    LevelLoadedHook level_loaded_hook_;
    EnemyAddedHook enemy_added_hook_;
    TowerAddedHook tower_added_hook_;
    NotificationHook notification_hook_;
    StateChangedHook state_changed_hook_;
};

#endif
