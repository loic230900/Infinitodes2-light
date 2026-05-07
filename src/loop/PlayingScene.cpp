#include "loop/PlayingScene.hpp"

#include "render/HUD.hpp"
#include "input/InputHandler.hpp"
#include "world/Modifier.hpp"
#include "world/Partie.hpp"
#include "render/Renderer.hpp"
#include "world/Tower.hpp"

#include <SDL2/SDL.h>

PlayingScene::PlayingScene(Partie& partie, HUD& hud,
                           int map_width, int map_height, int topbar_h)
    : partie_(partie), hud_(hud)
    , map_width_(map_width), map_height_(map_height), topbar_h_(topbar_h)
{}

void PlayingScene::handle_input(const InputHandler& input) {
    if (input.pressed(SDL_SCANCODE_RIGHT) || input.pressed(SDL_SCANCODE_DOWN))
        partie_.select_next_spot();
    if (input.pressed(SDL_SCANCODE_LEFT) || input.pressed(SDL_SCANCODE_UP))
        partie_.select_prev_spot();

    if (input.mouse_clicked()) {
        const Vec2 mouse = input.mouse_position();
        if (!hud_.handle_click(mouse)) {
            const Vec2 world{mouse.x, mouse.y - static_cast<float>(topbar_h_)};
            const bool inside = world.x >= 0.0f && world.y >= 0.0f
                             && world.x <  static_cast<float>(map_width_)
                             && world.y <  static_cast<float>(map_height_);
            if (inside) {
                if (partie_.placing_modifier().has_value()) {
                    partie_.try_place_modifier_at(world);
                } else {
                    partie_.select_spot_at_world(world);
                }
            }
        }
    }
    if (input.mouse_right_clicked()) partie_.cancel_placing_modifier();

    if (input.pressed(SDL_SCANCODE_1)) partie_.try_place_tower(TowerType::Basic);
    if (input.pressed(SDL_SCANCODE_2)) partie_.try_place_tower(TowerType::Sniper);
    if (input.pressed(SDL_SCANCODE_3)) partie_.try_place_tower(TowerType::Cannon);
    if (input.pressed(SDL_SCANCODE_4)) partie_.try_place_tower(TowerType::Freezing);
    if (input.pressed(SDL_SCANCODE_5)) partie_.try_place_tower(TowerType::Antiair);

    if (input.pressed(SDL_SCANCODE_6)) partie_.try_start_placing_modifier(ModifierType::Damage);
    if (input.pressed(SDL_SCANCODE_7)) partie_.try_start_placing_modifier(ModifierType::Range);
    if (input.pressed(SDL_SCANCODE_8)) partie_.try_start_placing_modifier(ModifierType::AttackSpeed);

    if (input.pressed(SDL_SCANCODE_U))      partie_.try_upgrade_tower();
    if (input.pressed(SDL_SCANCODE_SPACE))  partie_.toggle_pause();
    if (input.pressed(SDL_SCANCODE_RETURN)) partie_.call_next_wave();
}

void PlayingScene::update(float delta) {
    partie_.update(delta);
}

void PlayingScene::render(Renderer& renderer, Vec2 mouse_pos) const {
    SDL_Rect game_viewport{0, topbar_h_, map_width_, map_height_};
    SDL_RenderSetViewport(renderer.get(), &game_viewport);

    partie_.map().render(renderer);

    const auto& spots = partie_.map().tower_spots();
    const std::size_t sel = partie_.selected_spot_index();
    if (sel < spots.size()) {
        const int  s   = partie_.map().case_size();
        const Vec2 pos = spots[sel];
        SDL_Rect rect = {
            static_cast<int>(pos.x) - s / 2,
            static_cast<int>(pos.y) - s / 2,
            s, s
        };
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer.get(), 255, 255, 0, 100);
        SDL_RenderFillRect(renderer.get(), &rect);
    }

    for (const auto& m : partie_.modifiers()) m->render(renderer);

    // ghost + cercle de portee a la souris pendant un placement de modificateur
    if (partie_.placing_modifier().has_value()) {
        const Vec2 ml{mouse_pos.x, mouse_pos.y - static_cast<float>(topbar_h_)};
        if (ml.x >= 0.0f && ml.y >= 0.0f &&
            ml.x < static_cast<float>(map_width_) &&
            ml.y < static_cast<float>(map_height_)) {
            Modifier::draw_ghost        (renderer, ml, *partie_.placing_modifier());
            Modifier::draw_radius_circle(renderer, ml, *partie_.placing_modifier());
        }
    }

    // cercle de portee au survol d'un modificateur deja pose
    {
        const Vec2  ml{mouse_pos.x, mouse_pos.y - static_cast<float>(topbar_h_)};
        const float half_sq = static_cast<float>(Modifier::SIZE * Modifier::SIZE) / 4.0f;
        for (const auto& m : partie_.modifiers()) {
            if (m->position().distance_squared_to(ml) <= half_sq) {
                Modifier::draw_radius_circle(renderer, m->position(), m->type());
                break;
            }
        }
    }

    // cercle de portee au survol d'une tour deja posee
    {
        const Vec2  ml{mouse_pos.x, mouse_pos.y - static_cast<float>(topbar_h_)};
        const float case_half    = static_cast<float>(partie_.map().case_size()) / 2.0f;
        const float case_half_sq = case_half * case_half;
        for (const auto& t : partie_.towers()) {
            if (t->position().distance_squared_to(ml) <= case_half_sq) {
                t->draw_range_circle(renderer);
                break;
            }
        }
    }

    // cercle de portee de la tour sur le spot selectionne au clavier
    if (const Tower* selected = partie_.tower_at_spot(partie_.selected_spot_index())) {
        selected->draw_range_circle(renderer);
    }

    for (const auto& t : partie_.towers())      t->render(renderer);
    for (const auto& e : partie_.enemies())     e->render(renderer);
    for (const auto& p : partie_.projectiles()) p->render(renderer);

    SDL_RenderSetViewport(renderer.get(), nullptr);
    hud_.render(renderer, mouse_pos);
}
