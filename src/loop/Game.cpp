#include "loop/Game.hpp"
#include "loop/HudActions.hpp"
#include "loop/PlayingScene.hpp"
#include "loop/EndScene.hpp"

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
    partie_.set_state_changed_hook([this](Partie::State s) { on_state_changed(s); });

    partie_.start();

    HudActions actions;
    actions.place_tower          = [this](TowerType t)    { partie_.try_place_tower(t); };
    actions.upgrade_tower        = [this]                 { partie_.try_upgrade_tower(); };
    actions.start_place_modifier = [this](ModifierType t) { partie_.try_start_placing_modifier(t); };
    actions.restart              = [this]                 { partie_.try_restart_current(); };
    actions.next_level           = [this]                 { partie_.try_load_next_level(); };
    hud_.bind(partie_, std::move(actions), WINDOW_WIDTH, WINDOW_HEIGHT,
              [this](TowerType t) { return tower_sprite(t); },
              [this](EnemyType t) { return enemy_sprite(t); });

    // start() ne declenche pas state_changed (Playing -> Playing est filtre),
    // donc on instancie la PlayingScene initiale a la main.
    current_scene_ = std::make_unique<PlayingScene>(
        partie_, hud_, MAP_WIDTH, MAP_HEIGHT, HUD::TOPBAR_H);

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

        input_.poll();
        if (input_.quit_requested()) { running_ = false; continue; }

        current_scene_->handle_input(input_);
        hud_.update(delta);
        current_scene_->update(delta);

        renderer_.clear();
        current_scene_->render(renderer_, input_.mouse_position());
        renderer_.present();

        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();
        if (frame_duration < TARGET_FRAME_TIME) {
            SDL_Delay(static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f));
        }
    }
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

void Game::on_state_changed(Partie::State state) {
    switch (state) {
        case Partie::State::Playing:
            current_scene_ = std::make_unique<PlayingScene>(
                partie_, hud_, MAP_WIDTH, MAP_HEIGHT, HUD::TOPBAR_H);
            break;
        case Partie::State::Victory:
        case Partie::State::Defeat:
            current_scene_ = std::make_unique<EndScene>(
                partie_, hud_, MAP_WIDTH, MAP_HEIGHT, HUD::TOPBAR_H);
            break;
    }
}

const Texture* Game::tower_sprite(TowerType type) const {
    auto it = tower_sprites_.find(type);
    return (it == tower_sprites_.end()) ? nullptr : it->second.get();
}

const Texture* Game::enemy_sprite(EnemyType type) const {
    auto it = enemy_sprites_.find(type);
    return (it == enemy_sprites_.end()) ? nullptr : it->second.get();
}
