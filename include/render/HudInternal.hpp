#ifndef HUD_INTERNAL_HPP
#define HUD_INTERNAL_HPP

#include "render/Renderer.hpp"
#include "render/Texture.hpp"
#include "render/SDLDeleters.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>

/// @brief Palette + helpers de rendu partages par les sous-modules
///        de la HUD (HudButton, HudTopBar, HudSidePanel, HudBottomBar,
///        HudEndOverlay, HUD facade pour les notifications).
///        Header non public : inclu uniquement par les .cpp de la HUD.
namespace hud {

constexpr SDL_Color COLOR_TEXT        = {235, 235, 235, 255};
constexpr SDL_Color COLOR_DIM         = {170, 170, 170, 255};
constexpr SDL_Color COLOR_WARN        = {230, 180,  60, 255};
constexpr SDL_Color COLOR_PANEL       = { 20,  20,  30, 200};
constexpr SDL_Color COLOR_BORDER      = { 80,  80, 100, 255};
constexpr SDL_Color COLOR_MONEY       = {100, 220, 100, 255};
constexpr SDL_Color COLOR_LIVES_LOW   = {220,  70,  70, 255};
constexpr SDL_Color COLOR_BTN_BG      = { 45,  45,  65, 255};
constexpr SDL_Color COLOR_BTN_HOVER   = { 75,  75, 105, 255};
constexpr SDL_Color COLOR_BTN_DISABLE = { 30,  30,  40, 255};
constexpr SDL_Color COLOR_OVERLAY     = {  0,   0,   0, 180};
constexpr SDL_Color COLOR_TITLE_WIN   = {100, 220, 100, 255};   // aligne sur COLOR_MONEY
constexpr SDL_Color COLOR_TITLE_LOSE  = {220,  70,  70, 255};   // aligne sur COLOR_LIVES_LOW

/// @brief Fond colore + bordure pour un panneau de la HUD.
inline void draw_panel(Renderer& renderer, SDL_Rect rect, SDL_Color color) {
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer.get(), &rect);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer.get(), &rect);
}

/// @brief Rasterise text TTF en surface puis en texture, blit a (x, y).
///        font non-proprietaire : la duree de vie est garantie par l'appelant.
inline void render_text(Renderer& renderer, TTF_Font* font,
                        const std::string& text, int x, int y, SDL_Color color) {
    if (text.empty()) return;
    SDLSurfacePtr surf(TTF_RenderUTF8_Blended(font, text.c_str(), color));
    if (!surf) return;
    SDLTexturePtr tex(SDL_CreateTextureFromSurface(renderer.get(), surf.get()));
    if (!tex) return;
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer.get(), tex.get(), nullptr, &dst);
}

} // namespace hud

#endif
