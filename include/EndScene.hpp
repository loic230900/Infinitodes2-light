#ifndef END_SCENE_HPP
#define END_SCENE_HPP

#include "Scene.hpp"

class Game;
class Partie;
class HUD;

/// @brief Scene affichee a la fin de partie (Victoire ou Defaite).
///        Simulation gelee, seuls les boutons R (rejouer) et N (niveau
///        suivant) sont actifs. Quand le joueur clique l'un d'eux,
///        Partie change d'etat et Game swap pour une PlayingScene
///        via le hook state_changed.
class EndScene : public Scene {
public:
    EndScene(Game& game, Partie& partie, HUD& hud,
             int map_width, int map_height, int topbar_h);

    void handle_input(const InputHandler& input) override;
    void update(float /*delta*/) override {}    // simulation figee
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
