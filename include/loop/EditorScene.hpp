#ifndef EDITOR_SCENE_HPP
#define EDITOR_SCENE_HPP

#include "loop/Scene.hpp"
#include "world/Map.hpp"
#include "render/HudButton.hpp"

#include <memory>
#include <string>
#include <vector>

class Renderer;
class Font;
class Texture;
class InputHandler;

/// @brief Scene d'edition de cartes : peinture case-par-case (clic + drag),
///        palette de brushs, sauvegarde et rechargement. Possede la Map en
///        cours d'edition. Mode autonome, ne touche ni a Partie ni au HUD.
class EditorScene : public Scene {
public:
    EditorScene(std::unique_ptr<Map> map,
                std::string save_path,
                int statusbar_y,
                int palette_x,
                int palette_w,
                int window_w,
                int window_h,
                std::shared_ptr<Texture> grass,
                std::shared_ptr<Texture> path_tile,
                std::shared_ptr<Texture> spot_tile,
                const Font& font);

    void handle_input(const InputHandler& input) override;
    void update(float delta) override;
    void render(Renderer& renderer, Vec2 mouse_pos) const override;

private:
    void build_palette();
    void paint_at(Vec2 mouse);
    void save();
    void reload();
    void new_blank_map();
    bool inside_map(Vec2 mouse) const;
    std::string diagnose() const;
    void draw_statusbar(Renderer& renderer) const;
    void draw_ghost(Renderer& renderer, Vec2 mouse) const;

    std::unique_ptr<Map>     map_;
    std::string              save_path_;
    int                      statusbar_y_;
    int                      palette_x_;
    int                      palette_w_;
    int                      window_w_;
    int                      window_h_;
    CaseType                 brush_ = CaseType::Empty;
    bool                     dirty_ = false;
    int                      last_painted_row_ = -1;
    int                      last_painted_col_ = -1;
    std::shared_ptr<Texture> grass_;
    std::shared_ptr<Texture> path_tile_;
    std::shared_ptr<Texture> spot_tile_;
    const Font&              font_;
    std::vector<HudButton>   palette_buttons_;
    std::vector<CaseType>    brush_of_button_;
};

#endif
