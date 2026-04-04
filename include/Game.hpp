#ifndef GAME_HPP
#define GAME_HPP

#include "Window.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Map.hpp"

/// @brief Classe principale:  possede tous les systemes, execute la boucle de jeu
class Game {
public:
    Game();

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
    bool running_ = true;
};

#endif