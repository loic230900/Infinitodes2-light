#ifndef GAME_HPP
#define GAME_HPP

#include "Window.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Map.hpp"
#include "Enemy.hpp"
#include "Wave.hpp"
#include "Tower.hpp"
#include "Projectile.hpp"
#include "HUD.hpp"
#include <vector>
#include <memory>
#include <string>
#include <cstddef>

/// @brief Classe principale: possede tous les systemes, execute la boucle de jeu
class Game {
public:
    /// @brief Cree le jeu avec la carte specifiee
    /// @param map_path Chemin vers le fichier de carte ASCII
    explicit Game(const std::string& map_path);

    /// @brief Non copiable : une seule instance de jeu
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    /// @brief Lance la boucle de jeu
    void run();

    // accesseurs d'observation utilises par la HUD (const-correct, non-proprietaires)
    int money() const;
    int lives() const;
    std::size_t selected_spot_index() const;
    const Map& map() const;
    const WaveManager& wave_manager() const;
    const std::vector<std::unique_ptr<Tower>>& towers() const;

    /// @brief Tente de poser une tour du type donne sur le spot selectionne.
    ///        Public: declenchable depuis le clavier ou depuis les boutons HUD.
    void try_place_tower(TowerType type);

    /// @brief Tente d'ameliorer la tour presente sur le spot selectionne.
    void try_upgrade_tower();

private:
    void handle_input();
    void update(float delta);
    void render();

    /// @brief Selectionne le spot dont la case contient la position souris (coord. fenetre).
    ///        Pas d operation si le clic n'est sur aucun spot.
    void select_spot_at(Vec2 mouse);

    // dimensions de la surface de jeu (carte + sprites)
    static constexpr int MAP_WIDTH     = 800;
    static constexpr int MAP_HEIGHT    = 600;

    // dimensions fenetre = carte + marges HUD (constantes publiques dans HUD)
    static constexpr int WINDOW_WIDTH  = MAP_WIDTH  + HUD::SIDEBAR_W;
    static constexpr int WINDOW_HEIGHT = MAP_HEIGHT + HUD::TOPBAR_H + HUD::BOTTOMBAR_H;

    static constexpr int STARTING_MONEY = 300;
    static constexpr int STARTING_LIVES = 20;
    static constexpr const char* FONT_PATH = "assets/fonts/DejaVuSans.ttf";

    Window window_;
    Renderer renderer_;
    InputHandler input_;
    Map map_;
    WaveManager wave_manager_;
    HUD hud_;

    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<std::unique_ptr<Tower>> towers_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;

    std::size_t selected_spot_ = 0;
    int money_   = STARTING_MONEY;
    int lives_   = 20;
    bool paused_ = false;
    bool running_ = true;
};

#endif
