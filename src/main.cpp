#include "loop/Game.hpp"
#include "loop/Editor.hpp"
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

    // parsing CLI : --editor PATH [WxH] active le mode editeur de cartes.
    // Tout autre argument est traite comme un chemin de niveau (mode jeu).
    bool editor_mode = false;
    std::string editor_path;
    int editor_w = 10;
    int editor_h = 8;
    std::vector<std::string> levels;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--editor" && i + 1 < argc) {
            editor_mode = true;
            editor_path = argv[++i];
            if (i + 1 < argc) {
                std::string s = argv[i + 1];
                const auto x = s.find('x');
                if (x != std::string::npos) {
                    try {
                        editor_w = std::stoi(s.substr(0, x));
                        editor_h = std::stoi(s.substr(x + 1));
                        ++i;
                    } catch (...) {
                        // dimensions optionnelles invalides : on garde 10x8
                    }
                }
            }
        } else {
            levels.emplace_back(std::move(arg));
        }
    }
    if (!editor_mode && levels.empty()) {
        levels = {
            "assets/maps/map.txt",
            "assets/maps/map2.txt",
            "assets/maps/map3.txt"
        };
    }

    try {
        if (editor_mode) {
            Editor editor(std::move(editor_path), editor_w, editor_h);
            editor.run();
        } else {
            Game game(std::move(levels));
            game.run();
        }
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
