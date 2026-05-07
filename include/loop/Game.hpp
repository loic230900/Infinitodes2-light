#ifndef GAME_HPP
#define GAME_HPP

#include "render/Window.hpp"
#include "render/Renderer.hpp"
#include "input/InputHandler.hpp"
#include "world/Partie.hpp"
#include "render/HUD.hpp"
#include "loop/Scene.hpp"
#include "render/TextureManager.hpp"
#include "render/SpriteRegistry.hpp"
#include "render/Font.hpp"
#include "world/Tower.hpp"
#include "world/Enemy.hpp"

#include <memory>
#include <string>
#include <vector>

class Texture;
class Map;

/// @brief Boucle de jeu et possession des ressources SDL.
///        Toute la simulation vit dans Partie. Le rendu et la gestion
///        des entrees sont delegues a une Scene polymorphique courante,
///        que Game swap au gre des transitions d'etat de Partie via le
///        hook state_changed.
class Game {
public:
    explicit Game(std::vector<std::string> level_paths);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void run();

private:
    void load_sprites();
    const Texture* tower_sprite(TowerType type) const;
    const Texture* enemy_sprite(EnemyType type) const;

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
    SpriteRegistry sprites_;

    std::shared_ptr<Font> tower_label_font_;

    Partie                 partie_;
    std::unique_ptr<Scene> current_scene_;

    bool running_ = true;
};

#endif
