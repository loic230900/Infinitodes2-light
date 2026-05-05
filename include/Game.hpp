#ifndef GAME_HPP
#define GAME_HPP

#include "Window.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Partie.hpp"
#include "HUD.hpp"
#include "Scene.hpp"
#include "TextureManager.hpp"
#include "Font.hpp"
#include "Texture.hpp"
#include "Tower.hpp"
#include "Enemy.hpp"
#include "Modifier.hpp"
#include "Map.hpp"
#include "Vec2.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

/// @brief Boucle de jeu et possession des ressources SDL.
///        Toute la simulation vit dans Partie. Le rendu et la gestion
///        des entrees sont delegues a une Scene polymorphique courante,
///        que Game swap au gre des transitions d'etat de Partie via le
///        hook state_changed.
class Game {
public:
    using GameState = Partie::State;

    explicit Game(std::vector<std::string> level_paths);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void run();

    int                 money()                const { return partie_.money(); }
    int                 lives()                const { return partie_.lives(); }
    std::size_t         selected_spot_index()  const { return partie_.selected_spot_index(); }
    GameState           state()                const { return partie_.state(); }
    bool                has_next_level()       const { return partie_.has_next_level(); }
    std::optional<ModifierType> placing_modifier() const { return partie_.placing_modifier(); }
    int                 next_modifier_cost(ModifierType t) const { return partie_.next_modifier_cost(t); }

    const Map&         map()          const { return partie_.map(); }
    const WaveManager& wave_manager() const { return partie_.wave_manager(); }
    const std::vector<std::unique_ptr<Tower>>&    towers()    const { return partie_.towers(); }
    const std::vector<std::unique_ptr<Modifier>>& modifiers() const { return partie_.modifiers(); }
    const Tower* tower_at_spot(std::size_t i) const { return partie_.tower_at_spot(i); }

    void try_place_tower(TowerType type)            { partie_.try_place_tower(type); }
    void try_upgrade_tower()                        { partie_.try_upgrade_tower(); }
    void try_start_placing_modifier(ModifierType t) { partie_.try_start_placing_modifier(t); }
    void try_place_modifier_at(Vec2 screen_pos);
    void cancel_placing_modifier()                  { partie_.cancel_placing_modifier(); }
    void try_restart_current()                      { partie_.try_restart_current(); }
    void try_load_next_level()                      { partie_.try_load_next_level(); }

    const Texture* tower_sprite(TowerType type) const;
    const Texture* enemy_sprite(EnemyType type) const;

private:
    void load_sprites();

    void on_level_loaded  (Map& map);
    void on_enemy_added   (Enemy& enemy);
    void on_tower_added   (Tower& tower);
    void on_state_changed (Partie::State state);

    static constexpr int MAP_WIDTH       = 800;
    static constexpr int MAP_HEIGHT      = 600;
    static constexpr int WINDOW_WIDTH    = MAP_WIDTH  + HUD::SIDEBAR_W;
    static constexpr int WINDOW_HEIGHT   = MAP_HEIGHT + HUD::TOPBAR_H + HUD::BOTTOMBAR_H;
    static constexpr int STARTING_MONEY  = 350;
    static constexpr int STARTING_LIVES  = 30;
    static constexpr const char* FONT_PATH             = "assets/fonts/DejaVuSans.ttf";
    static constexpr int         TOWER_LABEL_FONT_SIZE = 10;

    Window         window_;
    Renderer       renderer_;
    InputHandler   input_;
    HUD            hud_;
    TextureManager textures_;

    std::shared_ptr<Font> tower_label_font_;

    std::unordered_map<TowerType, std::shared_ptr<Texture>> tower_sprites_;
    std::unordered_map<EnemyType, std::shared_ptr<Texture>> enemy_sprites_;
    std::shared_ptr<Texture> grass_tile_;
    std::shared_ptr<Texture> path_tile_;
    std::shared_ptr<Texture> spot_tile_;

    Partie                 partie_;
    std::unique_ptr<Scene> current_scene_;

    bool running_ = true;
};

#endif
