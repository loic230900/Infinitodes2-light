#ifndef END_SCENE_HPP
#define END_SCENE_HPP

#include "loop/Scene.hpp"

class Partie;
class HUD;

/// @brief Scene de fin de partie (Victoire / Defaite). Simulation gelee,
///        seuls R (rejouer) et N (niveau suivant) sont actifs. Le clic
///        change l'etat de Partie ; Game swap pour une PlayingScene via
///        le hook state_changed.
class EndScene : public Scene {
public:
    EndScene(Partie& partie, HUD& hud,
             int map_width, int map_height, int topbar_h);

    void handle_input(const InputHandler& input) override;
    void update(float /*delta*/) override {}
    void render(Renderer& renderer, Vec2 mouse_pos) const override;

private:
    Partie& partie_;
    HUD& hud_;
    int map_width_;
    int map_height_;
    int topbar_h_;
};

#endif
