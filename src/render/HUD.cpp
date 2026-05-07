#include "render/HUD.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"

#include <SDL2/SDL.h>
#include <algorithm>
#include <utility>

HUD::HUD(const std::string& font_path)
    : font_       (font_path, FONT_SIZE)
    , small_font_ (font_path, FONT_SIZE_SMALL)
    , title_font_ (font_path, FONT_SIZE_TITLE)
    , topbar_     (font_)
    , sidepanel_  (font_, small_font_)
    , bottombar_  (small_font_)
    , endoverlay_ (font_, title_font_)
{}

void HUD::bind(const Partie& partie, HudActions actions,
               int window_width, int window_height,
               TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite) {
    // bottombar_ : aucun bind ; la legende est statique.
    topbar_   .bind(partie);
    sidepanel_.bind(partie, actions,
                    window_width, window_height,
                    std::move(tower_sprite), std::move(enemy_sprite));
    endoverlay_.bind(partie, std::move(actions),
                     window_width, window_height);
}

void HUD::push_notification(std::string text, float duration) {
    if (notifications_.size() >= MAX_NOTIFICATIONS)
        notifications_.pop_front();
    notifications_.push_back({std::move(text), duration, duration});
}

void HUD::update(float delta) {
    for (auto& n : notifications_) n.remaining -= delta;
    notifications_.erase(
        std::remove_if(notifications_.begin(), notifications_.end(),
            [](const Notification& n) { return n.remaining <= 0.0f; }),
        notifications_.end()
    );
}

std::size_t HUD::notification_count() const {
    return notifications_.size();
}

void HUD::draw_notifications(Renderer& renderer, int win_w, int win_h) const {
    // bande sous la zone map uniquement (x [0, win_w - SIDEBAR_W]),
    // juste au-dessus de la bottombar. La sidebar a droite n'est pas
    // touchee. Visible seulement quand il y a des notifs.
    if (notifications_.empty()) return;

    SDL_Rect bar{
        0,
        win_h - BOTTOMBAR_H - NOTIF_BAR_H,
        win_w - SIDEBAR_W,
        NOTIF_BAR_H
    };
    hud::draw_panel(renderer, bar, hud::COLOR_PANEL);

    constexpr int LINE_H = FONT_SIZE_SMALL + 3;

    int y = bar.y + PADDING;
    for (auto it = notifications_.rbegin(); it != notifications_.rend(); ++it) {
        const Notification& n = *it;
        const float window    = std::min(n.initial, FADE_OUT_WINDOW);
        const float ratio     = (n.remaining < FADE_OUT_WINDOW)
                                ? n.remaining / window
                                : 1.0f;
        const Uint8 alpha     = static_cast<Uint8>(ratio * 235.0f);
        hud::render_text(renderer, small_font_.get(), n.text,
                         PADDING, y, {235, 235, 235, alpha});
        y += LINE_H;
    }
}

void HUD::render(Renderer& renderer, Vec2 mouse_pos) const {
    int win_w = 0, win_h = 0;
    SDL_GetRendererOutputSize(renderer.get(), &win_w, &win_h);
    topbar_   .render(renderer,            win_w);
    sidepanel_.render(renderer, mouse_pos, win_w, win_h);
    draw_notifications(renderer,           win_w, win_h);
    bottombar_.render(renderer,            win_w, win_h);
}

void HUD::render_end_overlay(Renderer& renderer, Vec2 mouse_pos) const {
    int win_w = 0, win_h = 0;
    SDL_GetRendererOutputSize(renderer.get(), &win_w, &win_h);
    endoverlay_.render(renderer, mouse_pos, win_w, win_h);
}

bool HUD::handle_click(Vec2 mouse_pos) {
    return sidepanel_.handle_click(mouse_pos);
}

void HUD::handle_click_end(Vec2 mouse_pos) {
    endoverlay_.handle_click(mouse_pos);
}
