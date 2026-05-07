#ifndef EDITOR_HPP
#define EDITOR_HPP

#include "render/Window.hpp"
#include "render/Renderer.hpp"
#include "render/TextureManager.hpp"
#include "render/SpriteRegistry.hpp"
#include "render/Font.hpp"
#include "input/InputHandler.hpp"
#include "loop/EditorScene.hpp"

#include <memory>
#include <string>

/// @brief Boucle SDL du mode editeur, parallele a Game. Tente de charger
///        la carte depuis save_path ; si l'ouverture echoue ou que la
///        carte n'est pas valide, repart sur une grille vierge aux
///        dimensions demandees.
class Editor {
public:
    Editor(std::string save_path, int map_width_cells, int map_height_cells);

    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void run();

private:
    static std::unique_ptr<Map> try_load_map(const std::string& path,
                                             int fallback_w, int fallback_h);

    static constexpr int CASE_PIXELS = 64;
    static constexpr int PALETTE_W   = 200;
    static constexpr int STATUSBAR_H = 28;
    static constexpr const char* FONT_PATH = "assets/fonts/DejaVuSans.ttf";
    static constexpr int FONT_SIZE = 14;

    std::string                  save_path_;
    std::unique_ptr<Map>         map_;
    Window                       window_;
    Renderer                     renderer_;
    InputHandler                 input_;
    TextureManager               textures_;
    SpriteRegistry               sprites_;
    Font                         font_;
    std::unique_ptr<EditorScene> scene_;
};

#endif
