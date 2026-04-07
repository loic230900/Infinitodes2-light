#include "Game.hpp"
#include <chrono>
#include <algorithm>
#include <iostream>
#include <SDL2/SDL.h>

Game::Game(const std::string& map_path)
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , map_(map_path)
    , wave_manager_(static_cast<int>(map_.tower_spots().size()))
{
    std::cout << " Infinitode 2 " << std::endl;
    std::cout << "Carte : " << map_path << " ("
              << map_.width() << "x" << map_.height() << ", "
              << map_.tower_spots().size() << " emplacements tour)" << std::endl;
    std::cout << "ENTREE : lancer / sauter le delai" << std::endl;
    std::cout << "ECHAP  : quitter" << std::endl;
    std::cout << "Vies: " << lives_ << std::endl;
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
        update(delta);
        render();

        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();

        if (frame_duration < TARGET_FRAME_TIME) {
            auto sleep_ms = static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f);
            SDL_Delay(sleep_ms);
        }
    }
}

void Game::handle_input() {
    input_.poll();
    if (input_.quit_requested()) {
        running_ = false;
        return;
    }

    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_RETURN]) {
        wave_manager_.call_next_wave();
    }
}

void Game::update(float delta) {
    //si la carte est vide, prevenir le wave manager
    if (enemies_.empty()) {
        wave_manager_.notify_map_clear();
    }

    // spawn des ennemis
    wave_manager_.update(delta, enemies_, map_.path());

    // deplacement des ennemis
    for (auto& enemy : enemies_) {
        enemy->update(delta);
    }

    // traiter les ennemis arrives a la sortie
    for (const auto& enemy : enemies_) {
        if (enemy->has_reached_exit()) {
            --lives_;
            std::cout << "Ennemi passe ! Vies: " << lives_ << std::endl;
        }
    }

    // retirer les ennemis morts ou sortis
    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(),
            [](const auto& e) {
                return !e->is_alive() || e->has_reached_exit();
            }),
        enemies_.end()
    );

    // game over
    if (lives_ <= 0) {
        std::cout << " GAME OVER " << std::endl;
        running_ = false;
    }

    // victoire
    if (wave_manager_.all_waves_spawned() && enemies_.empty()) {
        std::cout << "VICTOIRE" << std::endl;
        running_ = false;
    }
}

void Game::render() {
    renderer_.clear();
    map_.render(renderer_);

    for (const auto& enemy : enemies_) {
        enemy->render(renderer_);
    }

    renderer_.present();
}