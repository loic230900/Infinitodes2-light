#ifndef PLAYING_SCENE_HPP
#define PLAYING_SCENE_HPP

#include "Scene.hpp"

class Game;
class Partie;
class HUD;

/// @brief Scene de gameplay normal : controles 1-8, U, Espace, Entree,
///        clic sur la map (placement / selection de spot), HUD interactive.
class PlayingScene : public Scene {
public:
    PlayingScene(Game& game, Partie& partie, HUD& hud,
                 int map_width, int map_height, int topbar_h);

    void handle_input(const InputHandler& input) override;
    void update(float delta) override;
    void render(Renderer& renderer, Vec2 mouse_pos) const override;

private:
    Game&   game_;
    Partie& partie_;
    HUD&    hud_;
    int     map_width_;
    int     map_height_;
    int     topbar_h_;
};

#endif
