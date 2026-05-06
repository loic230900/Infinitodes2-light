#include "loop/Game.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init: " << SDL_GetError() << std::endl;
        return 1;
    }
    if (TTF_Init() != 0) {
        std::cerr << "TTF_Init: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    // IMG_Init(IMG_INIT_PNG) charge le plugin PNG. Retour = bitmask des plugins
    // reellement inities: si 0 ou PNG absent on arrete.
    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
        std::cerr << "IMG_Init: " << IMG_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    // liste des niveaux : argv si fourni, sinon trois cartes livrees avec le jeu.
    // L'ordre de la liste determine la sequence du bouton "Niveau suivant".
    std::vector<std::string> levels;
    if (argc > 1) {
        levels.reserve(static_cast<std::size_t>(argc - 1));
        for (int i = 1; i < argc; ++i) {
            levels.emplace_back(argv[i]);
        }
    } else {
        levels = {
            "assets/maps/map.txt",
            "assets/maps/map2.txt",
            "assets/maps/map3.txt"
        };
    }

    try {
        Game game(std::move(levels));
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Erreur: " << e.what() << std::endl;
        IMG_Quit();
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return 0;
}
