#include "Game.hpp"
#include <SDL2/SDL.h>
#include <iostream>

int main(int, char*[]) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init: " << SDL_GetError() << std::endl;
        return 1;
    }

    try {
        Game game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Erreur: " << e.what() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Quit();
    return 0;
}
