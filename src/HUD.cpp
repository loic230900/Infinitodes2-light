#include "HUD.hpp"
#include "Renderer.hpp"
#include "Game.hpp"
#include "Map.hpp"
#include "Tower.hpp"
#include "Wave.hpp"

#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <memory>
#include <sstream>
#include <string>

namespace {

// deleters RAII locaux pour les ressources SDL creees/detruites a chaque frame
struct SDLSurfaceDeleter { void operator()(SDL_Surface* s) const { if (s) SDL_FreeSurface(s);    } };
struct SDLTextureDeleter { void operator()(SDL_Texture* t) const { if (t) SDL_DestroyTexture(t); } };
using SDLSurfacePtr = std::unique_ptr<SDL_Surface, SDLSurfaceDeleter>;
using SDLTexturePtr = std::unique_ptr<SDL_Texture, SDLTextureDeleter>;

// palettes
constexpr SDL_Color COLOR_TEXT      = {235, 235, 235, 255};
constexpr SDL_Color COLOR_DIM       = {170, 170, 170, 255};
constexpr SDL_Color COLOR_WARN      = {230, 180,  60, 255};
constexpr SDL_Color COLOR_PANEL     = { 20,  20,  30, 200};
constexpr SDL_Color COLOR_BORDER    = { 80,  80, 100, 255};
constexpr SDL_Color COLOR_MONEY     = {100, 220, 100, 255};
constexpr SDL_Color COLOR_LIVES_LOW = {220,  70,  70, 255};

constexpr int   LIVES_LOW_THRESHOLD = 5;    // sous ce seuil les vies passent en rouge
constexpr float COUNTDOWN_FULL      = 5.0f; // doit correspondre a WaveManager::COUNTDOWN_DURATION

// libelle d'un TowerType pour l'affichage
std::string tower_label(TowerType t) {
    switch (t) {
        case TowerType::Basic:    return "Basic";
        case TowerType::Sniper:   return "Sniper";
        case TowerType::Cannon:   return "Cannon";
        case TowerType::Freezing: return "Freezing";
        case TowerType::Antiair:  return "Antiair";
    }
    return "?";
}

// recherche la tour posee sur un spot par comparaison de position
const Tower* find_tower_at(const std::vector<std::unique_ptr<Tower>>& towers, Vec2 pos) {
    auto it = std::find_if(towers.begin(), towers.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    return (it == towers.end()) ? nullptr : it->get();
}

// helper partage par draw_text et draw_text_small
// prend TTF_Font* non-proprietaire : duree de vie garantie par l'appelant (membre de HUD)
void render_text(Renderer& renderer, TTF_Font* font,
                 const std::string& text, int x, int y, SDL_Color color) {
    if (text.empty()) return;
    SDLSurfacePtr surf(TTF_RenderUTF8_Blended(font, text.c_str(), color));
    if (!surf) return;
    SDLTexturePtr tex(SDL_CreateTextureFromSurface(renderer.get(), surf.get()));
    if (!tex) return;
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer.get(), tex.get(), nullptr, &dst);
}

} // namespace

HUD::HUD(const std::string& font_path)
    : font_(font_path, FONT_SIZE)
    , small_font_(font_path, FONT_SIZE_SMALL)
{}

void HUD::draw_panel(Renderer& renderer, SDL_Rect rect, SDL_Color color) const {
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer.get(), &rect);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer.get(), &rect);
}

void HUD::draw_text(Renderer& r, const std::string& text,
                    int x, int y, SDL_Color color) const {
    render_text(r, font_.get(), text, x, y, color);
}

void HUD::draw_text_small(Renderer& r, const std::string& text,
                          int x, int y, SDL_Color color) const {
    render_text(r, small_font_.get(), text, x, y, color);
}

void HUD::draw_top_bar(Renderer& renderer, const Game& game, int win_w) const {
    SDL_Rect bar{0, 0, win_w, TOPBAR_H};
    draw_panel(renderer, bar, COLOR_PANEL);

    const WaveManager& wm = game.wave_manager();

    // label blanc + valeur coloree en deux appels successifs
    // x avance apres chaque token via TTF_SizeUTF8
    int x = PADDING;
    const int y = PADDING;

    auto draw_labeled = [&](const std::string& label, const std::string& value, SDL_Color vc) {
        draw_text(renderer, label, x, y, COLOR_TEXT);
        int lw = 0, lh = 0;
        TTF_SizeUTF8(font_.get(), label.c_str(), &lw, &lh);
        x += lw;
        draw_text(renderer, value, x, y, vc);
        int vw = 0, vh = 0;
        TTF_SizeUTF8(font_.get(), value.c_str(), &vw, &vh);
        x += vw;
    };

    const SDL_Color lives_color = (game.lives() <= LIVES_LOW_THRESHOLD)
                                  ? COLOR_LIVES_LOW : COLOR_TEXT;
    draw_labeled("Argent : ", std::to_string(game.money()), COLOR_MONEY);
    draw_labeled("   Vies : ", std::to_string(game.lives()), lives_color);

    // etat de la vague, centre-droite
    std::ostringstream right;
    right << "Vague " << wm.current_wave_number() << "/" << wm.total_waves() << "  ";
    if      (wm.all_waves_spawned()) right << "terminee";
    else if (wm.counting_down())     right << "dans "
                                           << static_cast<int>(wm.time_until_next_wave() + 0.5f)
                                           << "s";
    else if (wm.spawning())          right << "en cours";
    else                             right << "ENTREE pour lancer";
    draw_text(renderer, right.str(), win_w / 2 + PADDING, y, COLOR_WARN);

    // barre ambre qui se vide pendant le countdown
    if (wm.counting_down()) {
        const float ratio = wm.time_until_next_wave() / COUNTDOWN_FULL;
        const int   bar_w = static_cast<int>(win_w * ratio);
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer.get(), COLOR_WARN.r, COLOR_WARN.g, COLOR_WARN.b, 180);
        SDL_Rect cdown{0, TOPBAR_H - COUNTDOWN_BAR_H, bar_w, COUNTDOWN_BAR_H};
        SDL_RenderFillRect(renderer.get(), &cdown);
    }
}

void HUD::draw_right_panel(Renderer& renderer, const Game& game,
                           int win_w, int win_h) const {
    SDL_Rect panel{
        win_w - SIDEBAR_W, TOPBAR_H,
        SIDEBAR_W, win_h - TOPBAR_H - BOTTOMBAR_H
    };
    draw_panel(renderer, panel, COLOR_PANEL);

    const auto& spots = game.map().tower_spots();
    const std::size_t idx = game.selected_spot_index();
    if (idx >= spots.size()) return;

    const int x = panel.x + PADDING;
    int       y = panel.y + PADDING;

    draw_text(renderer, "Spot selectionne", x, y, COLOR_WARN);
    y += LINE_HEIGHT;

    // separateur sous le titre
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawLine(renderer.get(),
        panel.x + PADDING,             y,
        panel.x + SIDEBAR_W - PADDING, y);
    y += PADDING + 2;

    const Tower* tower = find_tower_at(game.towers(), spots[idx]);
    if (tower == nullptr) {
        draw_text(renderer, "Vide - couts :", x, y, COLOR_DIM);
        y += LINE_HEIGHT;

        const TowerType types[] = {
            TowerType::Basic, TowerType::Sniper, TowerType::Cannon,
            TowerType::Freezing, TowerType::Antiair
        };
        int key = 1;
        for (TowerType t : types) {
            std::ostringstream line;
            line << key++ << ". " << tower_label(t) << " : " << Tower::cost_of(t);
            draw_text(renderer, line.str(), x, y, COLOR_TEXT);
            y += LINE_HEIGHT;
        }
    } else {
        std::ostringstream header;
        header << tower_label(tower->type()) << "  niv." << tower->upgrade_level();
        draw_text(renderer, header.str(), x, y, COLOR_TEXT);
        y += LINE_HEIGHT;

        std::ostringstream dmg, rng;
        dmg << "Degats : " << static_cast<int>(tower->damage() + 0.5f);
        rng << "Portee : " << static_cast<int>(tower->range()  + 0.5f);
        draw_text(renderer, dmg.str(), x, y, COLOR_DIM); y += LINE_HEIGHT;
        draw_text(renderer, rng.str(), x, y, COLOR_DIM); y += LINE_HEIGHT;

        if (tower->can_upgrade()) {
            std::ostringstream up;
            up << "U : upgrade (" << tower->upgrade_cost() << ")";
            draw_text(renderer, up.str(), x, y, COLOR_WARN);
        } else {
            draw_text(renderer, "niveau max", x, y, COLOR_WARN);
        }
    }
}

void HUD::draw_bottom_bar(Renderer& renderer, int win_w, int win_h) const {
    SDL_Rect bar{0, win_h - BOTTOMBAR_H, win_w, BOTTOMBAR_H};
    draw_panel(renderer, bar, COLOR_PANEL);

    const std::string legend =
        "FLECHES: spot   1-5: poser   U: upgrade   "
        "ENTREE: vague   ESPACE: pause   ECHAP: quitter";
    draw_text_small(renderer, legend,
                    PADDING, win_h - BOTTOMBAR_H + PADDING, COLOR_DIM);
}

void HUD::render(Renderer& renderer, const Game& game) const {
    int win_w = 0, win_h = 0;
    SDL_GetRendererOutputSize(renderer.get(), &win_w, &win_h);
    draw_top_bar    (renderer, game, win_w);
    draw_right_panel(renderer, game, win_w, win_h);
    draw_bottom_bar (renderer,       win_w, win_h);
}
