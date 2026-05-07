#include "loop/EndScene.hpp"

#include "world/Enemy.hpp"
#include "render/HUD.hpp"
#include "input/InputHandler.hpp"
#include "world/Modifier.hpp"
#include "world/Partie.hpp"
#include "world/Projectile.hpp"
#include "render/Renderer.hpp"
#include "world/Tower.hpp"

#include <SDL2/SDL.h>

EndScene::EndScene(Partie& partie, HUD& hud,
                   int map_width, int map_height, int topbar_h)
    : partie_(partie),
      hud_(hud),
      map_width_(map_width),
      map_height_(map_height),
      topbar_h_(topbar_h) {}

void EndScene::handle_input(const InputHandler& input) {
    if (input.mouse_clicked())
        hud_.handle_click_end(input.mouse_position());
    if (input.pressed(SDL_SCANCODE_R)) partie_.try_restart_current();
    if (input.pressed(SDL_SCANCODE_N)) partie_.try_load_next_level();
}

void EndScene::render(Renderer& renderer, Vec2 mouse_pos) const {
    // monde fige derriere l'overlay : map et entites dans leur dernier etat,
    // sans les apercus de placement (qui n'ont pas de sens en fin de partie).
    SDL_Rect game_viewport{0, topbar_h_, map_width_, map_height_};
    SDL_RenderSetViewport(renderer.get(), &game_viewport);

    partie_.map().render(renderer);
    for (const auto& m : partie_.modifiers())   m->render(renderer);
    for (const auto& t : partie_.towers())      t->render(renderer);
    for (const auto& e : partie_.enemies())     e->render(renderer);
    for (const auto& p : partie_.projectiles()) p->render(renderer);

    SDL_RenderSetViewport(renderer.get(), nullptr);
    hud_.render(renderer, mouse_pos);
    hud_.render_end_overlay(renderer, mouse_pos);
}
