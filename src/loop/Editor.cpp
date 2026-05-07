#include "loop/Editor.hpp"
#include "world/Map.hpp"

#include <SDL2/SDL.h>
#include <chrono>
#include <iostream>
#include <utility>

std::unique_ptr<Map> Editor::try_load_map(const std::string& path,
                                          int fallback_w, int fallback_h) {
    try {
        return std::make_unique<Map>(path);
    } catch (const std::runtime_error& e) {
        std::cout << "Carte " << path << " indisponible (" << e.what()
                  << "), creation d'une grille " << fallback_w << "x"
                  << fallback_h << "\n";
        return Map::empty(fallback_w, fallback_h);
    }
}

Editor::Editor(std::string save_path, int map_width_cells, int map_height_cells)
    : save_path_(std::move(save_path)),
      map_(try_load_map(save_path_, map_width_cells, map_height_cells)),
      window_("Infinitode 2 - editeur",
              map_->width()  * CASE_PIXELS + PALETTE_W,
              map_->height() * CASE_PIXELS + STATUSBAR_H),
      renderer_(window_),
      font_(FONT_PATH, FONT_SIZE) {
    sprites_.load_all(renderer_, textures_);

    const int statusbar_y = map_->height() * CASE_PIXELS;
    const int palette_x   = map_->width()  * CASE_PIXELS;
    const int win_w       = palette_x + PALETTE_W;
    const int win_h       = statusbar_y + STATUSBAR_H;

    scene_ = std::make_unique<EditorScene>(
        std::move(map_), save_path_,
        statusbar_y, palette_x, PALETTE_W, win_w, win_h,
        sprites_.grass_tile(), sprites_.path_tile(), sprites_.spot_tile(),
        font_);

    std::cout << "Editeur de cartes\n"
              << "Fichier : " << save_path_ << "\n"
              << "1-5 : selection pinceau (Gomme/Chemin/Emplacement/Spawn/Sortie)\n"
              << "Clic gauche maintenu : peint les cases survolees\n"
              << "S : sauver, L : recharger, N : nouvelle carte vierge, Echap : quitter\n";
}

void Editor::run() {
    static constexpr float TARGET_FPS = 60.0f;
    static constexpr float TARGET_FRAME_TIME = 1.0f / TARGET_FPS;
    auto last_time = std::chrono::steady_clock::now();
    bool running = true;

    while (running) {
        auto frame_start = std::chrono::steady_clock::now();
        float delta = std::chrono::duration<float>(frame_start - last_time).count();
        last_time = frame_start;

        input_.poll();
        if (input_.quit_requested()) { running = false; continue; }

        scene_->handle_input(input_);
        scene_->update(delta);

        renderer_.clear();
        scene_->render(renderer_, input_.mouse_position());
        renderer_.present();

        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();
        if (frame_duration < TARGET_FRAME_TIME) {
            SDL_Delay(static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f));
        }
    }
}
