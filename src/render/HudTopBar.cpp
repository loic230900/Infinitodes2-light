#include "render/HudTopBar.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Font.hpp"
#include "render/HUD.hpp"
#include "world/Partie.hpp"
#include "world/Wave.hpp"

#include <SDL2/SDL_ttf.h>
#include <sstream>
#include <string>

namespace {

constexpr int   LIVES_LOW_THRESHOLD = 5;     // sous ce seuil les vies passent en rouge
constexpr float COUNTDOWN_FULL      = 5.0f;  // doit correspondre a WaveManager::COUNTDOWN_DURATION

} // namespace

HudTopBar::HudTopBar(const Font& font)
    : font_(font)
{}

void HudTopBar::bind(const Partie& partie) {
    partie_ = &partie;
}

void HudTopBar::render(Renderer& renderer, int win_w) const {
    if (partie_ == nullptr) return;

    SDL_Rect bar{0, 0, win_w, HUD::TOPBAR_H};
    hud::draw_panel(renderer, bar, hud::COLOR_PANEL);

    const WaveManager& wm = partie_->wave_manager();

    // label blanc + valeur coloree en deux appels successifs ;
    // x avance apres chaque token via TTF_SizeUTF8.
    int x = HUD::PADDING;
    const int y = HUD::PADDING;

    auto draw_labeled = [&](const std::string& label,
                            const std::string& value, SDL_Color vc) {
        hud::render_text(renderer, font_.get(), label, x, y, hud::COLOR_TEXT);
        int lw = 0, lh = 0;
        TTF_SizeUTF8(font_.get(), label.c_str(), &lw, &lh);
        x += lw;
        hud::render_text(renderer, font_.get(), value, x, y, vc);
        int vw = 0, vh = 0;
        TTF_SizeUTF8(font_.get(), value.c_str(), &vw, &vh);
        x += vw;
    };

    const SDL_Color lives_color = (partie_->lives() <= LIVES_LOW_THRESHOLD)
                                  ? hud::COLOR_LIVES_LOW : hud::COLOR_TEXT;
    draw_labeled("Argent : ",
                 std::to_string(partie_->money()) + " $", hud::COLOR_MONEY);
    draw_labeled("   Vies : ",
                 std::to_string(partie_->lives()), lives_color);

    // etat de la vague, centre-droite
    std::ostringstream right;
    right << "Vague " << wm.current_wave_number() << "/" << wm.total_waves() << "  ";
    if      (wm.all_waves_spawned()) right << "terminee";
    else if (wm.counting_down())     right << "dans "
                                           << static_cast<int>(wm.time_until_next_wave() + 0.5f)
                                           << "s";
    else if (wm.spawning())          right << "en cours";
    else                             right << "ENTREE pour lancer";
    hud::render_text(renderer, font_.get(), right.str(),
                     win_w / 2 + HUD::PADDING, y, hud::COLOR_WARN);

    // barre ambre qui se vide pendant le countdown
    if (wm.counting_down()) {
        const float ratio = wm.time_until_next_wave() / COUNTDOWN_FULL;
        const int   bar_w = static_cast<int>(win_w * ratio);
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer.get(),
            hud::COLOR_WARN.r, hud::COLOR_WARN.g, hud::COLOR_WARN.b, 180);
        SDL_Rect cdown{0, HUD::TOPBAR_H - HUD::COUNTDOWN_BAR_H,
                       bar_w, HUD::COUNTDOWN_BAR_H};
        SDL_RenderFillRect(renderer.get(), &cdown);
    }
}
