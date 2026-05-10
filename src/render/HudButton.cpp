#include "render/HudButton.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Texture.hpp"
#include "render/Font.hpp"

#include <SDL2/SDL_ttf.h>
#include <utility>

HudButton::HudButton(SDL_Rect rect, std::string label,
                     std::function<void()> callback)
    : rect_(rect), label_(std::move(label)), callback_(std::move(callback)) {}

bool HudButton::contains(Vec2 point) const {
    const int px = static_cast<int>(point.x);
    const int py = static_cast<int>(point.y);
    return px >= rect_.x && px < rect_.x + rect_.w
        && py >= rect_.y && py < rect_.y + rect_.h;
}

void HudButton::trigger() const {
    if (callback_) callback_();
}

void HudButton::render(Renderer& renderer, const Font& font,
                       bool hovered, bool enabled) const {
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    const SDL_Color bg = !enabled ? hud::COLOR_BTN_DISABLE
                         : hovered ? hud::COLOR_BTN_HOVER
                                   : hud::COLOR_BTN_BG;
    SDL_SetRenderDrawColor(renderer.get(), bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(renderer.get(), &rect_);
    SDL_SetRenderDrawColor(renderer.get(),
        hud::COLOR_BORDER.r, hud::COLOR_BORDER.g,
        hud::COLOR_BORDER.b, hud::COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer.get(), &rect_);

    constexpr int ICON_SIZE = 20;
    constexpr int ICON_PADDING = 4;
    int text_left = rect_.x + 6;
    if (icon_) {
        SDL_Rect dst{
            .x = rect_.x + ICON_PADDING,
            .y = rect_.y + (rect_.h - ICON_SIZE) / 2,
            .w = ICON_SIZE, .h = ICON_SIZE
        };
        SDL_RenderCopy(renderer.get(), icon_->get(), nullptr, &dst);
        text_left = dst.x + ICON_SIZE + ICON_PADDING;
    }

    int tw = 0, th = 0;
    TTF_SizeUTF8(font.get(), label_.c_str(), &tw, &th);
    const int ty = rect_.y + (rect_.h - th) / 2;
    const SDL_Color text_color = enabled ? hud::COLOR_TEXT : hud::COLOR_DIM;
    hud::render_text(renderer, font.get(), label_, text_left, ty, text_color);
}
