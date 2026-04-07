#ifndef GAME_HPP
#define GAME_HPP

#include "Window.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Map.hpp"
#include "Enemy.hpp"
#include "Wave.hpp"
#include <vector>
#include <memory>
#include <string>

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

    static constexpr int WINDOW_WIDTH = 800;
    static constexpr int WINDOW_HEIGHT = 600;

    Window window_;
    Renderer renderer_;
    InputHandler input_;
    Map map_;
    WaveManager wave_manager_;

    std::vector<std::unique_ptr<Enemy>> enemies_;
    int  lives_   = 20;
    bool running_ = true;
};

#endif