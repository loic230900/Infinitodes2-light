#include "Game.hpp"
#include <chrono>

Game::Game()
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , map_("assets/maps/map.txt")
{}

void Game::run() {
    auto last_time = std::chrono::steady_clock::now();

    while (running_){
        // calcul du delta time indiquant le temps ecoule depuis la derniere frame
        auto current_time = std::chrono::steady_clock::now();
        float delta = std::chrono::duration<float>(current_time - last_time).count();
        last_time = current_time;

        handle_input();
        update(delta);
        render();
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