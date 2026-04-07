#include "Game.hpp"
#include <chrono>

Game::Game()
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , map_("assets/maps/map.txt")
{}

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

        // limiteur de FPS
        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();

        if (frame_duration < TARGET_FRAME_TIME) {
            auto sleep_ms = static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f);
            SDL_Delay(sleep_ms);
        }
    }
}


void Game::handle_input(){
    input_.poll();
    if(input_.quit_requested()) {
        running_ = false;
    }
}

void Game::update(float /*delta*/){
    //todo logique du jeu
}

void Game::render() {
    renderer_.clear();
    map_.render(renderer_);
    renderer_.present();
}