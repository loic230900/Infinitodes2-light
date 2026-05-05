#include "Game.hpp"

#include <SDL2/SDL.h>
#include <chrono>
#include <iostream>
#include <utility>

Game::Game(std::vector<std::string> level_paths)
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , hud_(FONT_PATH)
    , textures_()
    , partie_(std::move(level_paths), STARTING_MONEY, STARTING_LIVES)
{
    tower_label_font_ = std::make_shared<Font>(FONT_PATH, TOWER_LABEL_FONT_SIZE);
    load_sprites();

    // hooks branches AVANT start(): sinon le 1er level_loaded (interne a
    // restart(0)) part a vide et les sprites de tuiles ne sont pas binds.
    partie_.set_level_loaded_hook ([this](Map& m)   { on_level_loaded(m); });
    partie_.set_enemy_added_hook  ([this](Enemy& e) { on_enemy_added(e);  });
    partie_.set_tower_added_hook  ([this](Tower& t) { on_tower_added(t);  });
    partie_.set_notification_hook ([this](const std::string& s) {
        hud_.push_notification(s);
    });

    partie_.start();
    hud_.bind(*this, WINDOW_WIDTH, WINDOW_HEIGHT);

    std::cout << " Infinitode 2 " << std::endl;
    std::cout << "Carte : " << partie_.map().width() << "x"
              << partie_.map().height() << ", "
              << partie_.map().tower_spots().size() << " emplacements tour" << std::endl;
    std::cout << "FLECHES       : selection emplacement de tour" << std::endl;
    std::cout << "1-5           : poser Basic / Sniper / Cannon / Freezing / Antiair" << std::endl;
    std::cout << "6-8           : modificateur Degats / Portee / Cadence (clic sur la carte)" << std::endl;
    std::cout << "ENTREE        : lancer la vague / sauter le delai" << std::endl;
    std::cout << "ESPACE        : play / pause" << std::endl;
    std::cout << "R / N         : rejouer / niveau suivant (ecran de fin)" << std::endl;
    std::cout << "ECHAP         : quitter" << std::endl;
}

void Game::run() {
    static constexpr float TARGET_FPS = 60.0f;
    static constexpr float TARGET_FRAME_TIME = 1.0f / TARGET_FPS;
    auto last_time = std::chrono::steady_clock::now();

    while (running_) {
        auto frame_start = std::chrono::steady_clock::now();
        float delta = std::chrono::duration<float>(frame_start - last_time).count();
        last_time = frame_start;

        handle_input();
        hud_.update(delta);
        partie_.update(delta);
        render();

        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();
        if (frame_duration < TARGET_FRAME_TIME) {
            SDL_Delay(static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f));
        }
    }
}

void Game::handle_input() {
    input_.poll();
    if (input_.quit_requested()) { running_ = false; return; }

    if (partie_.state() != Partie::State::Playing) {
        if (input_.mouse_clicked()) hud_.handle_click(input_.mouse_position(), *this);
        if (input_.pressed(SDL_SCANCODE_R)) try_restart_current();
        if (input_.pressed(SDL_SCANCODE_N)) try_load_next_level();
        return;
    }

    if (input_.pressed(SDL_SCANCODE_RIGHT) || input_.pressed(SDL_SCANCODE_DOWN))
        partie_.select_next_spot();
    if (input_.pressed(SDL_SCANCODE_LEFT) || input_.pressed(SDL_SCANCODE_UP))
        partie_.select_prev_spot();

    if (input_.mouse_clicked()) {
        const Vec2 mouse = input_.mouse_position();
        if (!hud_.handle_click(mouse, *this)) {
            const Vec2 world{mouse.x, mouse.y - static_cast<float>(HUD::TOPBAR_H)};
            const bool inside = world.x >= 0.0f && world.y >= 0.0f
                             && world.x <  static_cast<float>(MAP_WIDTH)
                             && world.y <  static_cast<float>(MAP_HEIGHT);
            if (inside) {
                if (partie_.placing_modifier().has_value()) {
                    partie_.try_place_modifier_at(world);
                } else {
                    partie_.select_spot_at_world(world);
                }
            }
        }
    }
    if (input_.mouse_right_clicked()) partie_.cancel_placing_modifier();

    if (input_.pressed(SDL_SCANCODE_1)) partie_.try_place_tower(TowerType::Basic);
    if (input_.pressed(SDL_SCANCODE_2)) partie_.try_place_tower(TowerType::Sniper);
    if (input_.pressed(SDL_SCANCODE_3)) partie_.try_place_tower(TowerType::Cannon);
    if (input_.pressed(SDL_SCANCODE_4)) partie_.try_place_tower(TowerType::Freezing);
    if (input_.pressed(SDL_SCANCODE_5)) partie_.try_place_tower(TowerType::Antiair);

    if (input_.pressed(SDL_SCANCODE_6)) partie_.try_start_placing_modifier(ModifierType::Damage);
    if (input_.pressed(SDL_SCANCODE_7)) partie_.try_start_placing_modifier(ModifierType::Range);
    if (input_.pressed(SDL_SCANCODE_8)) partie_.try_start_placing_modifier(ModifierType::AttackSpeed);

    if (input_.pressed(SDL_SCANCODE_U))      partie_.try_upgrade_tower();
    if (input_.pressed(SDL_SCANCODE_SPACE))  partie_.toggle_pause();
    if (input_.pressed(SDL_SCANCODE_RETURN)) partie_.call_next_wave();
}

void Game::try_place_modifier_at(Vec2 screen_pos) {
    const float wx = screen_pos.x;
    const float wy = screen_pos.y - static_cast<float>(HUD::TOPBAR_H);
    if (wx < 0.0f || wy < 0.0f ||
        wx >= static_cast<float>(MAP_WIDTH) ||
        wy >= static_cast<float>(MAP_HEIGHT)) return;
    partie_.try_place_modifier_at({wx, wy});
}

void Game::render() {
    renderer_.clear();

    SDL_Rect game_viewport{0, HUD::TOPBAR_H, MAP_WIDTH, MAP_HEIGHT};
    SDL_RenderSetViewport(renderer_.get(), &game_viewport);

    partie_.map().render(renderer_);

    const auto& spots = partie_.map().tower_spots();
    const std::size_t sel = partie_.selected_spot_index();
    if (sel < spots.size()) {
        const int s = partie_.map().case_size();
        const Vec2 pos = spots[sel];
        SDL_Rect rect = {
            static_cast<int>(pos.x) - s / 2,
            static_cast<int>(pos.y) - s / 2,
            s, s
        };
        SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer_.get(), 255, 255, 0, 100);
        SDL_RenderFillRect(renderer_.get(), &rect);
    }

    for (const auto& m : partie_.modifiers()) m->render(renderer_);

    // (#1 #2) apercu de placement : ghost carre + cercle de portee a la souris
    if (partie_.placing_modifier().has_value()) {
        const Vec2 ms = input_.mouse_position();
        const Vec2 ml{ms.x, ms.y - static_cast<float>(HUD::TOPBAR_H)};
        if (ml.x >= 0.0f && ml.y >= 0.0f &&
            ml.x < static_cast<float>(MAP_WIDTH) &&
            ml.y < static_cast<float>(MAP_HEIGHT)) {
            Modifier::draw_ghost        (renderer_, ml, *partie_.placing_modifier());
            Modifier::draw_radius_circle(renderer_, ml, *partie_.placing_modifier());
        }
    }

    // (#3) cercle de portee au survol d'un modificateur pose
    {
        const Vec2  ms      = input_.mouse_position();
        const Vec2  ml{ms.x, ms.y - static_cast<float>(HUD::TOPBAR_H)};
        const float half_sq = static_cast<float>(Modifier::SIZE * Modifier::SIZE) / 4.0f;
        for (const auto& m : partie_.modifiers()) {
            if (m->position().distance_squared_to(ml) <= half_sq) {
                Modifier::draw_radius_circle(renderer_, m->position(), m->type());
                break;
            }
        }
    }

    for (const auto& t : partie_.towers())      t->render(renderer_);
    for (const auto& e : partie_.enemies())     e->render(renderer_);
    for (const auto& p : partie_.projectiles()) p->render(renderer_);

    SDL_RenderSetViewport(renderer_.get(), nullptr);
    hud_.render(renderer_, *this, input_.mouse_position());
    renderer_.present();
}

void Game::load_sprites() {
    tower_sprites_[TowerType::Basic]    = textures_.load(renderer_, "assets/sprites/tower_basic.png");
    tower_sprites_[TowerType::Sniper]   = textures_.load(renderer_, "assets/sprites/tower_sniper.png");
    tower_sprites_[TowerType::Cannon]   = textures_.load(renderer_, "assets/sprites/tower_cannon.png");
    tower_sprites_[TowerType::Freezing] = textures_.load(renderer_, "assets/sprites/tower_freezing.png");
    tower_sprites_[TowerType::Antiair]  = textures_.load(renderer_, "assets/sprites/tower_antiair.png");

    enemy_sprites_[EnemyType::Regular] = textures_.load(renderer_, "assets/sprites/enemy_regular.png");
    enemy_sprites_[EnemyType::Fast]    = textures_.load(renderer_, "assets/sprites/enemy_fast.png");
    enemy_sprites_[EnemyType::Strong]  = textures_.load(renderer_, "assets/sprites/enemy_strong.png");
    enemy_sprites_[EnemyType::Armored] = textures_.load(renderer_, "assets/sprites/enemy_armored.png");
    enemy_sprites_[EnemyType::Heli]    = textures_.load(renderer_, "assets/sprites/enemy_heli.png");
    enemy_sprites_[EnemyType::Jet]     = textures_.load(renderer_, "assets/sprites/enemy_jet.png");

    grass_tile_ = textures_.load(renderer_, "assets/sprites/tile_grass.png");
    path_tile_  = textures_.load(renderer_, "assets/sprites/tile_path.png");
    spot_tile_  = textures_.load(renderer_, "assets/sprites/tile_spot.png");
}

void Game::on_level_loaded(Map& map) {
    map.set_sprites(grass_tile_, path_tile_, spot_tile_);
}

void Game::on_enemy_added(Enemy& enemy) {
    auto it = enemy_sprites_.find(enemy.type());
    if (it != enemy_sprites_.end()) enemy.set_sprite(it->second);
}

void Game::on_tower_added(Tower& tower) {
    auto it = tower_sprites_.find(tower.type());
    if (it != tower_sprites_.end()) tower.set_sprite(it->second);
    tower.set_font(tower_label_font_);
}

const Texture* Game::tower_sprite(TowerType type) const {
    auto it = tower_sprites_.find(type);
    return (it == tower_sprites_.end()) ? nullptr : it->second.get();
}

const Texture* Game::enemy_sprite(EnemyType type) const {
    auto it = enemy_sprites_.find(type);
    return (it == enemy_sprites_.end()) ? nullptr : it->second.get();
}
