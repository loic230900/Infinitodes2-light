#include "render/HudEndOverlay.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Font.hpp"
#include "render/HUD.hpp"
#include "world/Partie.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <utility>

HudEndOverlay::HudEndOverlay(const Font& font, const Font& title_font)
    : font_(font), title_font_(title_font) {}

void HudEndOverlay::bind(const Partie& partie, HudActions actions,
                         int win_w, int win_h) {
    partie_ = &partie;
    actions_ = std::move(actions);

    // boutons d'ecran de fin : centres dans la zone de jeu (hors
    // sidebar/bars). Taille plus genereuse que les boutons du panneau
    // pour lisibilite.
    constexpr int END_BUTTON_WIDTH = 220;
    constexpr int END_BUTTON_EXTRA_H = 8;
    const int end_btn_w = END_BUTTON_WIDTH;
    const int end_btn_h = HUD::BUTTON_H + END_BUTTON_EXTRA_H;
    const int game_cx = (win_w - HUD::SIDEBAR_W) / 2;
    const int game_area_h = win_h - HUD::TOPBAR_H - HUD::BOTTOMBAR_H;
    const int game_cy = HUD::TOPBAR_H + game_area_h / 2;

    SDL_Rect restart_rect{
        .x = game_cx - end_btn_w / 2,
        .y = game_cy + HUD::PADDING,
        .w = end_btn_w, .h = end_btn_h
    };
    restart_button_ = HudButton(restart_rect, "R : rejouer",
        [this] { if (actions_.restart) actions_.restart(); });

    SDL_Rect next_rect{
        .x = game_cx - end_btn_w / 2,
        .y = restart_rect.y + end_btn_h + HUD::BUTTON_SPACING * 2,
        .w = end_btn_w, .h = end_btn_h
    };
    next_level_button_ = HudButton(next_rect, "N : niveau suivant",
        [this] { if (actions_.next_level) actions_.next_level(); });
}

void HudEndOverlay::render(Renderer& renderer, Vec2 mouse,
                           int win_w, int win_h) const {
    if (partie_ == nullptr) return;

    // overlay sombre : couvre game zone + sidebar, preserve topbar et bottombar
    SDL_Rect overlay{
        .x = 0, .y = HUD::TOPBAR_H,
        .w = win_w, .h = win_h - HUD::TOPBAR_H - HUD::BOTTOMBAR_H
    };
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        hud::COLOR_OVERLAY.r, hud::COLOR_OVERLAY.g,
        hud::COLOR_OVERLAY.b, hud::COLOR_OVERLAY.a);
    SDL_RenderFillRect(renderer.get(), &overlay);

    // titre centre, couleur selon l'issue
    const bool won = (partie_->state() == Partie::State::Victory);
    const std::string title = won ? "VICTOIRE" : "DEFAITE";
    const SDL_Color color = won ? hud::COLOR_TITLE_WIN : hud::COLOR_TITLE_LOSE;

    int tw = 0, th = 0;
    TTF_SizeUTF8(title_font_.get(), title.c_str(), &tw, &th);

    const int game_area_h = win_h - HUD::TOPBAR_H - HUD::BOTTOMBAR_H;
    const int center_x = (win_w - HUD::SIDEBAR_W) / 2;
    const int center_y = HUD::TOPBAR_H + game_area_h / 2;

    hud::render_text(renderer, title_font_.get(), title,
                     center_x - tw / 2,
                     center_y - th - 3 * HUD::PADDING,
                     color);

    // boutons : rejouer toujours actif, niveau suivant selon disponibilite
    const bool next_enabled = partie_->has_next_level();
    restart_button_.render(renderer, font_,
                           restart_button_.contains(mouse), true);
    next_level_button_.render(renderer, font_,
                              next_level_button_.contains(mouse), next_enabled);
}

void HudEndOverlay::handle_click(Vec2 mouse) {
    if (partie_ == nullptr) return;
    if (restart_button_.contains(mouse)) {
        restart_button_.trigger();
    } else if (next_level_button_.contains(mouse)) {
        if (partie_->has_next_level()) next_level_button_.trigger();
    }
}
