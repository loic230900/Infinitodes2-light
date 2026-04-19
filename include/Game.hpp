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
#include <vector>
#include <memory>
#include <string>
#include <cstddef>

/// @brief Classe principale:  possede tous les systemes, execute la boucle de jeu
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

private:
    void handle_input();
    void update(float delta);
    void render();

    /// @brief Tente de poser une tour du type donne sur le spot selectionne
    void try_place_tower(TowerType type);

    /// @brief Tente d'ameliorer la tour presente sur le spot selectionne
    void try_upgrade_tower();


    static constexpr int WINDOW_WIDTH = 800;
    static constexpr int WINDOW_HEIGHT = 600;
    static constexpr int STARTING_MONEY = 300;
    static constexpr int STARTING_LIVES = 20;

    Window window_;
    Renderer renderer_;
    InputHandler input_;
    Map map_;
    WaveManager wave_manager_;

    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<std::unique_ptr<Tower>> towers_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;

    std::size_t selected_spot_ = 0;
    int money_ = STARTING_MONEY;
    int  lives_   = 20;
    bool paused_ = false;
    bool running_ = true;
};

#endif