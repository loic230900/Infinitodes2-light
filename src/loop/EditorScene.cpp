#include "loop/EditorScene.hpp"
#include "render/HUD.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Font.hpp"
#include "render/Texture.hpp"
#include "input/InputHandler.hpp"
#include "Unreachable.hpp"

#include <SDL2/SDL.h>
#include <array>
#include <iostream>
#include <utility>

namespace {

const char* brush_label(CaseType type) {
    switch (type) {
        case CaseType::Empty: return "Gomme";
        case CaseType::Path: return "Chemin";
        case CaseType::TowerSpot: return "Emplacement";
        case CaseType::Spawn: return "Spawn";
        case CaseType::Exit: return "Sortie";
    }
    unreachable("brush_label: CaseType inconnu");
}

SDL_Color brush_color(CaseType type) {
    switch (type) {
        case CaseType::Empty: return {34, 139, 34, 140};
        case CaseType::Path: return {210, 180, 140, 140};
        case CaseType::TowerSpot: return {160, 160, 160, 140};
        case CaseType::Spawn: return {70, 130, 180, 160};
        case CaseType::Exit: return {180, 60, 60, 160};
    }
    unreachable("brush_color: CaseType inconnu");
}

} // namespace

EditorScene::EditorScene(std::unique_ptr<Map> map,
                         std::string save_path,
                         int statusbar_y,
                         int palette_x,
                         int palette_w,
                         int window_w,
                         int window_h,
                         std::shared_ptr<Texture> grass,
                         std::shared_ptr<Texture> path_tile,
                         std::shared_ptr<Texture> spot_tile,
                         const Font& font)
    : map_(std::move(map)),
      save_path_(std::move(save_path)),
      statusbar_y_(statusbar_y),
      palette_x_(palette_x),
      palette_w_(palette_w),
      window_w_(window_w),
      window_h_(window_h),
      grass_(std::move(grass)),
      path_tile_(std::move(path_tile)),
      spot_tile_(std::move(spot_tile)),
      font_(font) {
    map_->set_sprites(grass_, path_tile_, spot_tile_);
    build_palette();
}

void EditorScene::build_palette() {
    const int btn_x = palette_x_ + HUD::PADDING;
    const int btn_w = palette_w_ - 2 * HUD::PADDING;
    int btn_y = HUD::PADDING;

    int shortcut = 1;
    auto add_brush = [&](CaseType type) {
        SDL_Rect rect{.x = btn_x, .y = btn_y, .w = btn_w, .h = HUD::BUTTON_H};
        std::string label = std::to_string(shortcut) + ". " + brush_label(type);
        palette_buttons_.emplace_back(rect, std::move(label),
            [this, type]{ brush_ = type; });
        brush_of_button_.push_back(type);
        btn_y += HUD::BUTTON_H + HUD::BUTTON_SPACING;
        ++shortcut;
    };

    add_brush(CaseType::Empty);
    add_brush(CaseType::Path);
    add_brush(CaseType::TowerSpot);
    add_brush(CaseType::Spawn);
    add_brush(CaseType::Exit);

    btn_y += HUD::PADDING;
    auto add_action = [&](std::string label, std::function<void()> cb) {
        SDL_Rect rect{.x = btn_x, .y = btn_y, .w = btn_w, .h = HUD::BUTTON_H};
        palette_buttons_.emplace_back(rect, std::move(label), std::move(cb));
        brush_of_button_.push_back(CaseType::Empty);
        btn_y += HUD::BUTTON_H + HUD::BUTTON_SPACING;
    };

    add_action("Sauver (S)", [this]{ save(); });
    add_action("Recharger (L)", [this]{ reload(); });
    add_action("Nouvelle (N)", [this]{ new_blank_map(); });
}

bool EditorScene::inside_map(Vec2 mouse) const {
    return mouse.x >= 0 && mouse.x < palette_x_
        && mouse.y >= 0 && mouse.y < statusbar_y_;
}

void EditorScene::paint_at(Vec2 mouse) {
    auto [row, col] = map_->pixel_to_grid(mouse);
    if (row < 0 || row >= map_->height() || col < 0 || col >= map_->width()) return;
    if (row == last_painted_row_ && col == last_painted_col_) return;
    if (map_->case_at(row, col) == brush_) {
        last_painted_row_ = row;
        last_painted_col_ = col;
        return;
    }
    map_->set_case(row, col, brush_);
    last_painted_row_ = row;
    last_painted_col_ = col;
    dirty_ = true;
}

void EditorScene::save() {
    if (save_path_.empty()) {
        std::cerr << "Sauvegarde impossible: aucun chemin de sortie defini\n";
        return;
    }
    try {
        map_->save_to_file(save_path_);
        dirty_ = false;
        std::cout << "Carte enregistree dans " << save_path_ << "\n";
    } catch (const std::runtime_error& e) {
        std::cerr << "Sauvegarde impossible: " << e.what() << "\n";
    }
}

void EditorScene::reload() {
    if (save_path_.empty()) {
        std::cerr << "Rechargement impossible: aucun chemin source defini\n";
        return;
    }
    try {
        auto reloaded = std::make_unique<Map>(save_path_);
        reloaded->set_sprites(grass_, path_tile_, spot_tile_);
        map_ = std::move(reloaded);
        dirty_ = false;
        std::cout << "Carte rechargee depuis " << save_path_ << "\n";
    } catch (const std::runtime_error& e) {
        std::cerr << "Rechargement impossible: " << e.what() << "\n";
    }
}

void EditorScene::new_blank_map() {
    auto blank = Map::empty(map_->width(), map_->height());
    blank->set_sprites(grass_, path_tile_, spot_tile_);
    map_ = std::move(blank);
    dirty_ = true;
    std::cout << "Nouvelle carte vierge\n";
}

void EditorScene::handle_input(const InputHandler& input) {
    static constexpr std::array<std::pair<SDL_Scancode, CaseType>, 5> shortcuts = {{
        {SDL_SCANCODE_1, CaseType::Empty},
        {SDL_SCANCODE_2, CaseType::Path},
        {SDL_SCANCODE_3, CaseType::TowerSpot},
        {SDL_SCANCODE_4, CaseType::Spawn},
        {SDL_SCANCODE_5, CaseType::Exit}
    }};
    for (const auto& [code, type] : shortcuts) {
        if (input.pressed(code)) brush_ = type;
    }
    if (input.pressed(SDL_SCANCODE_S)) save();
    if (input.pressed(SDL_SCANCODE_L)) reload();
    if (input.pressed(SDL_SCANCODE_N)) new_blank_map();

    const Vec2 mouse = input.mouse_position();

    // un nouveau clic gauche peut tomber sur un bouton de la palette : on
    // consume avant le drag-paint pour eviter de peindre derriere le bouton
    if (input.mouse_clicked()) {
        for (const HudButton& btn : palette_buttons_) {
            if (btn.contains(mouse)) {
                btn.trigger();
                last_painted_row_ = -1;
                last_painted_col_ = -1;
                return;
            }
        }
    }

    if (input.mouse_left_held() && inside_map(mouse)) {
        paint_at(mouse);
    } else {
        last_painted_row_ = -1;
        last_painted_col_ = -1;
    }
}

void EditorScene::update(float) {}

std::string EditorScene::diagnose() const {
    int spawn = 0;
    int exit = 0;
    for (int r = 0; r < map_->height(); ++r) {
        for (int c = 0; c < map_->width(); ++c) {
            const CaseType t = map_->case_at(r, c);
            if (t == CaseType::Spawn) ++spawn;
            else if (t == CaseType::Exit) ++exit;
        }
    }
    if (spawn == 0) return "[manque Spawn]";
    if (spawn > 1) return "[plusieurs Spawn]";
    if (exit == 0) return "[manque Sortie]";
    if (exit > 1) return "[plusieurs Sortie]";
    if (!map_->is_playable()) return "[Spawn et Sortie non relies par un chemin]";
    return "[OK]";
}

void EditorScene::draw_ghost(Renderer& renderer, Vec2 mouse) const {
    if (!inside_map(mouse)) return;
    auto [row, col] = map_->pixel_to_grid(mouse);
    if (row < 0 || row >= map_->height() || col < 0 || col >= map_->width()) return;

    SDL_Rect rect{
        .x = col * map_->case_size(), .y = row * map_->case_size(),
        .w = map_->case_size(), .h = map_->case_size()
    };
    const SDL_Color color = brush_color(brush_);
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer.get(), &rect);
    SDL_SetRenderDrawColor(renderer.get(), 240, 240, 240, 220);
    SDL_RenderDrawRect(renderer.get(), &rect);
}

void EditorScene::draw_statusbar(Renderer& renderer) const {
    SDL_Rect bar{.x = 0, .y = statusbar_y_, .w = window_w_, .h = HUD::TOPBAR_H};
    hud::draw_panel(renderer, bar, hud::COLOR_PANEL);

    const int text_y = statusbar_y_ + (HUD::TOPBAR_H - font_.point_size()) / 2;
    std::string left = "Pinceau: ";
    left += brush_label(brush_);
    if (dirty_) left += " *";
    left += "  |  ";
    left += diagnose();
    hud::render_text(renderer, font_.get(), left,
                     HUD::PADDING, text_y, hud::COLOR_TEXT);

    int lw = 0;
    int lh = 0;
    TTF_SizeUTF8(font_.get(), left.c_str(), &lw, &lh);
    const std::string help = "1-5 pinceau  |  drag pour peindre  |  S sauve  L recharge  N nouvelle  Echap quitte";
    hud::render_text(renderer, font_.get(), help,
                     HUD::PADDING + lw + HUD::PADDING * 2, text_y, hud::COLOR_DIM);
}

void EditorScene::render(Renderer& renderer, Vec2 mouse_pos) const {
    map_->render(renderer);
    draw_ghost(renderer, mouse_pos);

    SDL_Rect panel{.x = palette_x_, .y = 0, .w = palette_w_, .h = statusbar_y_};
    hud::draw_panel(renderer, panel, hud::COLOR_PANEL);

    for (std::size_t i = 0; i < palette_buttons_.size(); ++i) {
        const HudButton& btn = palette_buttons_[i];
        const bool is_brush_btn = i < 5;
        const bool active = is_brush_btn && brush_of_button_[i] == brush_;
        const bool hovered = btn.contains(mouse_pos) || active;
        btn.render(renderer, font_, hovered, true);
    }

    draw_statusbar(renderer);
}
