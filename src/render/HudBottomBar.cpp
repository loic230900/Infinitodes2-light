#include "render/HudBottomBar.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Font.hpp"
#include "render/HUD.hpp"

#include <SDL2/SDL.h>
#include <string>

HudBottomBar::HudBottomBar(const Font& small_font) : small_font_(small_font) {}

void HudBottomBar::render(Renderer& renderer, int win_w, int win_h) const {
    SDL_Rect bar{.x = 0, .y = win_h - HUD::BOTTOMBAR_H, .w = win_w, .h = HUD::BOTTOMBAR_H};
    hud::draw_panel(renderer, bar, hud::COLOR_PANEL);

    const std::string legend =
        "CLIC spot/bouton   FLECHES: spot   1-5: poser   6-8: modificateur   U: upgrade   "
        "ENTREE: vague   ESPACE: pause   ECHAP: quitter";
    hud::render_text(renderer, small_font_.get(), legend,
                     HUD::PADDING,
                     win_h - HUD::BOTTOMBAR_H + HUD::PADDING,
                     hud::COLOR_DIM);
}
