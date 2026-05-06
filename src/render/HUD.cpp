#include "render/HUD.hpp"
#include "render/Renderer.hpp"
#include "loop/Game.hpp"
#include "world/Partie.hpp"
#include "input/Map.hpp"
#include "world/Modifier.hpp"
#include "world/Tower.hpp"
#include "world/Wave.hpp"
#include "render/Texture.hpp"
#include "world/Enemy.hpp"
#include "render/SDLDeleters.hpp"

#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

namespace {

// palettes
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
constexpr SDL_Color COLOR_TITLE_WIN   = {100, 220, 100, 255};  // aligne sur COLOR_MONEY
constexpr SDL_Color COLOR_TITLE_LOSE  = {220,  70,  70, 255};  // aligne sur COLOR_LIVES_LOW

constexpr int   LIVES_LOW_THRESHOLD = 5;    // sous ce seuil les vies passent en rouge
constexpr float COUNTDOWN_FULL      = 5.0f; // doit correspondre a WaveManager::COUNTDOWN_DURATION

// ordre d'affichage des 5 boutons de pose (aligne avec les raccourcis 1..5)
constexpr std::array<TowerType, 5> PLACE_ORDER = {
    TowerType::Basic,
    TowerType::Sniper,
    TowerType::Cannon,
    TowerType::Freezing,
    TowerType::Antiair
};

// ordre d'affichage des 3 boutons de modificateur (aligne avec les raccourcis 6..8)
constexpr std::array<ModifierType, 3> MODIFIER_ORDER = {
    ModifierType::Damage,
    ModifierType::Range,
    ModifierType::AttackSpeed
};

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

// libelle d'un ModifierType pour l'affichage dans le bloc modificateurs
std::string modifier_label(ModifierType t) {
    switch (t) {
        case ModifierType::Damage:      return "Boost Degats";
        case ModifierType::Range:       return "Boost Portee";
        case ModifierType::AttackSpeed: return "Boost Cadence";
    }
    return "?";
}

// libelle d'un EnemyType pour l'affichage dans le bestiaire
std::string enemy_label(EnemyType t) {
    switch (t) {
        case EnemyType::Regular: return "Regular";
        case EnemyType::Fast:    return "Fast";
        case EnemyType::Strong:  return "Strong";
        case EnemyType::Armored: return "Armored";
        case EnemyType::Heli:    return "Heli";
        case EnemyType::Jet:     return "Jet";
    }
    return "?";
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

// formatage des stats: entier arrodni pour dmg/rng/proj_speed, 1 decimale pour attck_speed
std::string fmt_int(float v) {
    return std::to_string(static_cast<int>(v + 0.5f));
}

std::string fmt_rate(float v) {
    std::ostringstream o;
    o.precision(1);
    o << std::fixed << v;
    return o.str();
}

} // namespace

//HUD button

HUD::Button::Button(SDL_Rect rect, std::string label, std::function<void()> callback)
    :rect_(rect)
    , label_(std::move(label))
    , callback_(std::move(callback))
{}

bool HUD::Button::contains(Vec2 point) const {
    const int px = static_cast<int>(point.x);
    const int py = static_cast<int>(point.y);
     return px >= rect_.x && px < rect_.x + rect_.w
        && py >= rect_.y && py < rect_.y + rect_.h;
}

void HUD::Button::trigger() const {
    if (callback_) callback_();
}

void HUD::Button::render(Renderer& renderer, Font& font, bool hovered, bool enabled) const {
    // fond + bordure
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    const SDL_Color bg = !enabled ? COLOR_BTN_DISABLE
                       : hovered  ? COLOR_BTN_HOVER
                                  : COLOR_BTN_BG;
    SDL_SetRenderDrawColor(renderer.get(), bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(renderer.get(), &rect_);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer.get(), &rect_);

    // icone optionnelle 20x20 a gauche: pousse le texte a droite.
    constexpr int ICON_SIZE    = 20;
    constexpr int ICON_PADDING = 4;
    int text_left = rect_.x + 6;
    if (icon_) {
        SDL_Rect dst{
            rect_.x + ICON_PADDING,
            rect_.y + (rect_.h - ICON_SIZE) / 2,
            ICON_SIZE, ICON_SIZE
        };
        SDL_RenderCopy(renderer.get(), icon_->get(), nullptr, &dst);
        text_left = dst.x + ICON_SIZE + ICON_PADDING;
    }

    // texte: aligne apres l'icone (ou a gauche si pas d'icone), centre verticalement
    int tw = 0, th = 0;
    TTF_SizeUTF8(font.get(), label_.c_str(), &tw, &th);
    const int ty = rect_.y + (rect_.h - th) / 2;
    const SDL_Color text_color = enabled ? COLOR_TEXT : COLOR_DIM;
    render_text(renderer, font.get(), label_, text_left, ty, text_color);
}

//HUD principal

HUD::HUD(const std::string& font_path)
    : font_       (font_path, FONT_SIZE)
    , small_font_ (font_path, FONT_SIZE_SMALL)
    , title_font_ (font_path, FONT_SIZE_TITLE)
{}

void HUD::push_notification(std::string text, float duration) {
    if (notifications_.size() >= MAX_NOTIFICATIONS)
        notifications_.pop_front();
    notifications_.push_back({std::move(text), duration, duration});
}

void HUD::update(float delta) {
    for (auto& n : notifications_)
        n.remaining -= delta;
    notifications_.erase(
        std::remove_if(notifications_.begin(), notifications_.end(),
            [](const Notification& n) { return n.remaining <= 0.0f; }),
        notifications_.end()
    );
}

std::size_t HUD::notification_count() const {
    return notifications_.size();
}

void HUD::bind(const Partie& partie, HudActions actions,
               int window_width, int window_height,
               const Game& sprite_provider) {
    partie_          = &partie;
    sprite_provider_ = &sprite_provider;
    actions_         = std::move(actions);

    const int panel_x = window_width - SIDEBAR_W;
    const int btn_x   = panel_x + PADDING;
    const int btn_w   = SIDEBAR_W - 2 * PADDING;

    const int place_y_base = TOPBAR_H + PADDING + 3 * LINE_HEIGHT;
    for (std::size_t i = 0; i < PLACE_ORDER.size(); ++i) {
        const TowerType type = PLACE_ORDER[i];
        SDL_Rect rect{
            btn_x,
            place_y_base + static_cast<int>(i) * (BUTTON_H + BUTTON_SPACING),
            btn_w, BUTTON_H
        };
        std::ostringstream label;
        label << (i + 1) << ". " << tower_label(type) << " : " << Tower::cost_of(type) << " $";
        place_buttons_[i] = Button(rect, label.str(),
            [this, type] { if (actions_.place_tower) actions_.place_tower(type); });
        place_buttons_[i].set_icon(sprite_provider_->tower_sprite(type));
    }

    // 4 stats + 2 lignes XP (kills + palier) => bouton pousse a 9*LH
    const int upgrade_y = TOPBAR_H + PADDING + 9 * LINE_HEIGHT + PADDING;
    SDL_Rect up_rect{btn_x, upgrade_y, btn_w, BUTTON_H};
    upgrade_button_ = Button(up_rect, "U : upgrade",
        [this] { if (actions_.upgrade_tower) actions_.upgrade_tower(); });

    // boutons modificateurs: ancres juste au-dessus du bestiaire
    const int panel_y      = TOPBAR_H;
    const int panel_h      = window_height - TOPBAR_H - BOTTOMBAR_H;
    const int bestiary_y0  = panel_y + panel_h - BESTIARY_BLOCK_H - PADDING;
    const int mods_y_base  = bestiary_y0 - MODIFIER_BLOCK_H - PADDING;
    for (std::size_t i = 0; i < MODIFIER_ORDER.size(); ++i) {
        const ModifierType type = MODIFIER_ORDER[i];
        SDL_Rect rect{
            btn_x,
            mods_y_base + LINE_HEIGHT + PADDING
                + static_cast<int>(i) * (BUTTON_H + BUTTON_SPACING),
            btn_w, BUTTON_H
        };
        std::ostringstream label;
        label << (i + 6) << ". " << modifier_label(type);   // cout dessine dynamiquement
        modifier_buttons_[i] = Button(rect, label.str(),
            [this, type] {
                if (actions_.start_place_modifier) actions_.start_place_modifier(type);
            });
    }

    // boutons d'ecran de fin: centres dans la zone de jeu (hors sidebar/bars).
    // taille plus genereuse que les boutons du panneau pour lisibilite.
    const int end_btn_w   = 220;
    const int end_btn_h   = BUTTON_H + 8;
    const int game_cx     = (window_width  - SIDEBAR_W) / 2;
    const int game_area_h = window_height - TOPBAR_H - BOTTOMBAR_H;
    const int game_cy     = TOPBAR_H + game_area_h / 2;

    SDL_Rect restart_rect{
        game_cx - end_btn_w / 2,
        game_cy + PADDING,
        end_btn_w, end_btn_h
    };
    restart_button_ = Button(restart_rect, "R : rejouer",
        [this] { if (actions_.restart) actions_.restart(); });

    SDL_Rect next_rect{
        game_cx - end_btn_w / 2,
        restart_rect.y + end_btn_h + BUTTON_SPACING * 2,
        end_btn_w, end_btn_h
    };
    next_level_button_ = Button(next_rect, "N : niveau suivant",
        [this] { if (actions_.next_level) actions_.next_level(); });
}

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

void HUD::draw_top_bar(Renderer& renderer, int win_w) const {
    SDL_Rect bar{0, 0, win_w, TOPBAR_H};
    draw_panel(renderer, bar, COLOR_PANEL);

    const WaveManager& wm = partie_->wave_manager();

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

    const SDL_Color lives_color = (partie_->lives() <= LIVES_LOW_THRESHOLD)
                                  ? COLOR_LIVES_LOW : COLOR_TEXT;
    draw_labeled("Argent : ", std::to_string(partie_->money()) + " $", COLOR_MONEY);
    draw_labeled("   Vies : ", std::to_string(partie_->lives()), lives_color);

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

void HUD::draw_right_panel(Renderer& renderer,
                           Vec2 mouse, int win_w, int win_h) const {
    SDL_Rect panel{
        win_w - SIDEBAR_W, TOPBAR_H,
        SIDEBAR_W, win_h - TOPBAR_H - BOTTOMBAR_H
    };
    draw_panel(renderer, panel, COLOR_PANEL);

    const auto& spots = partie_->map().tower_spots();
    const std::size_t idx = partie_->selected_spot_index();
    if (idx >= spots.size()) return;

    const int x = panel.x + PADDING;
    int       y = panel.y + PADDING;

    draw_text(renderer, "Spot selectionne", x, y, COLOR_WARN);
    y += LINE_HEIGHT;

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawLine(renderer.get(),
        panel.x + PADDING,             y,
        panel.x + SIDEBAR_W - PADDING, y);
    y += PADDING + 2;

    const Tower* tower = partie_->tower_at_spot(idx);
    const int    money = partie_->money();

    if (tower == nullptr) {
        draw_text(renderer, "Vide - couts :", x, y, COLOR_DIM);

        for (std::size_t i = 0; i < place_buttons_.size(); ++i) {
            const Button& btn     = place_buttons_[i];
            const bool    enabled = money >= Tower::cost_of(PLACE_ORDER[i]);
            const bool    hovered = btn.contains(mouse);
            btn.render(renderer, const_cast<Font&>(font_), hovered, enabled);
        }

        // preview des stats du type survole, sous les boutons.
        // Apparait uniquement au hover pour ne pas bruiter quand la
        // souris n'est nulle part.
        const auto hovered_it = std::find_if(place_buttons_.begin(), place_buttons_.end(),
            [mouse](const Button& b) { return b.contains(mouse); });
        if (hovered_it != place_buttons_.end()) {
            const std::size_t hi = static_cast<std::size_t>(
                std::distance(place_buttons_.begin(), hovered_it));
            const TowerType   ht = PLACE_ORDER[hi];
            const TowerStats  hs = Tower::base_stats_of(ht);

            // y-base = juste sous les 5 boutons de pose, aligne avec
            // les positions figees dans bind()
            int py = TOPBAR_H + PADDING + 3 * LINE_HEIGHT
                   + static_cast<int>(place_buttons_.size())
                     * (BUTTON_H + BUTTON_SPACING) + PADDING;

            draw_text(renderer, "Apercu : " + tower_label(ht),
                      x, py, COLOR_WARN);                                  py += LINE_HEIGHT;
            draw_text(renderer, "Degats : "     + fmt_int(hs.damage),
                      x, py, COLOR_DIM);                                   py += LINE_HEIGHT;
            draw_text(renderer, "Portee : "     + fmt_int(hs.range),
                      x, py, COLOR_DIM);                                   py += LINE_HEIGHT;
            draw_text(renderer, "Cadence : "    + fmt_rate(hs.attack_speed) + "/s",
                      x, py, COLOR_DIM);                                   py += LINE_HEIGHT;
            draw_text(renderer, "Vit. proj. : " + fmt_int(hs.projectile_speed),
                      x, py, COLOR_DIM);
        }
    } else {
        std::ostringstream header;
        header << tower_label(tower->type()) << "  niv." << tower->upgrade_level();
        draw_text(renderer, header.str(), x, y, COLOR_TEXT); y += LINE_HEIGHT;

        const TowerStats cur = tower->effective_stats();
        const bool       upg = tower->can_upgrade();
        const TowerStats nx  = upg ? tower->next_level_effective_stats() : cur;

        // colonne preview : "-> N" aligne a droite du panneau,
        // COLOR_WARN pour attirer l'oeil sur le gain apporte
        const int preview_x = panel.x + SIDEBAR_W - PADDING - 70;

        auto draw_stat = [&](const std::string& label,
                             const std::string& cur_val,
                             const std::string& nx_val,
                             bool changed) {
            draw_text(renderer, label + " : " + cur_val, x, y, COLOR_DIM);
            if (upg && changed) {
                draw_text(renderer, "-> " + nx_val, preview_x, y, COLOR_WARN);
            }
            y += LINE_HEIGHT;
        };

        draw_stat("Degats",     fmt_int(cur.damage),
                                fmt_int(nx.damage),
                                cur.damage != nx.damage);
        draw_stat("Portee",     fmt_int(cur.range),
                                fmt_int(nx.range),
                                cur.range != nx.range);
        draw_stat("Cadence",    fmt_rate(cur.attack_speed) + "/s",
                                fmt_rate(nx.attack_speed) + "/s",
                                cur.attack_speed != nx.attack_speed);
        draw_stat("Vit. proj.", fmt_int(cur.projectile_speed),
                                fmt_int(nx.projectile_speed),
                                cur.projectile_speed != nx.projectile_speed);

        // (#4) boosts actifs : affiche les multiplicateurs modificateurs > 1
        {
            const TowerStats base = tower->stats();
            const float dm = cur.damage       / base.damage;
            const float rm = cur.range        / base.range;
            const float am = cur.attack_speed / base.attack_speed;
            if (dm > 1.001f || rm > 1.001f || am > 1.001f) {
                auto fmt_mult = [](float m) {
                    std::ostringstream o;
                    o.precision(2);
                    o << std::fixed << m;
                    return o.str();
                };
                std::ostringstream line;
                line << "Boosts :";
                if (dm > 1.001f) line << "  D x" << fmt_mult(dm);
                if (rm > 1.001f) line << "  P x" << fmt_mult(rm);
                if (am > 1.001f) line << "  C x" << fmt_mult(am);
                draw_text(renderer, line.str(), x, y, COLOR_MONEY);
                y += LINE_HEIGHT;
            }
        }

        // bloc XP : compteur kills + barre de progression + label prochain palier
        {
            const int   xp_cur = tower->xp();
            const int   tier   = tower->current_tier();

            std::ostringstream xp_line;
            xp_line << "Kills : " << xp_cur;
            draw_text(renderer, xp_line.str(), x, y, COLOR_DIM);

            if (tier < Tower::MAX_TIER) {
                const int next_seuil = Tower::XP_TIER_THRESHOLDS[tier];
                const int prev_seuil = (tier == 0)
                                       ? 0
                                       : Tower::XP_TIER_THRESHOLDS[tier - 1];
                const int   seg_total = next_seuil - prev_seuil;
                const int   seg_done  = xp_cur - prev_seuil;
                const float ratio     = static_cast<float>(seg_done)
                                      / static_cast<float>(seg_total);

                const int bar_x = panel.x + SIDEBAR_W - PADDING - 80;
                const int bar_y = y + (LINE_HEIGHT - 6) / 2;
                SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(),
                    COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, 200);
                SDL_Rect bg{bar_x, bar_y, 80, 6};
                SDL_RenderFillRect(renderer.get(), &bg);
                SDL_SetRenderDrawColor(renderer.get(),
                    COLOR_WARN.r, COLOR_WARN.g, COLOR_WARN.b, 220);
                SDL_Rect fg{bar_x, bar_y, static_cast<int>(80.0f * ratio), 6};
                SDL_RenderFillRect(renderer.get(), &fg);
                y += LINE_HEIGHT;

                std::ostringstream tier_line;
                tier_line << "Palier " << (tier + 1) << " a " << next_seuil << " kills";
                draw_text(renderer, tier_line.str(), x, y, COLOR_DIM);
                y += LINE_HEIGHT;
            } else {
                y += LINE_HEIGHT;
                draw_text(renderer, "Palier max", x, y, COLOR_WARN);
                y += LINE_HEIGHT;
            }
        }

        if (upg) {
            const bool enabled = money >= tower->upgrade_cost();
            const bool hovered = upgrade_button_.contains(mouse);
            upgrade_button_.render(renderer, const_cast<Font&>(font_), hovered, enabled);

            // cout a droite dans le rect du bouton, centre verticalement.
            // Superpose le rendu standard : libelle a gauche en TEXT/DIM,
            // cout en WARN/DIM selon si le joueur peut se le permettre.
            const SDL_Rect ub = upgrade_button_.rect();
            const std::string cost_str = std::to_string(tower->upgrade_cost()) + " $";
            int cw = 0, ch = 0;
            TTF_SizeUTF8(font_.get(), cost_str.c_str(), &cw, &ch);
            draw_text(renderer, cost_str,
                      ub.x + ub.w - 6 - cw,
                      ub.y + (ub.h - ch) / 2,
                      enabled ? COLOR_WARN : COLOR_DIM);
        } else {
            draw_text(renderer, "Niveau max", x, y, COLOR_WARN);
        }
    }

    draw_modifier_block(renderer, mouse, panel.x, panel.y, SIDEBAR_W, panel.h);
    draw_bestiary(renderer, panel.x, panel.y, SIDEBAR_W, panel.h);
}

void HUD::draw_bestiary(Renderer& renderer,
                        int panel_x, int panel_y,
                        int panel_w, int panel_h) const {
    constexpr std::array<EnemyType, 6> ORDER = {
        EnemyType::Regular,
        EnemyType::Fast,
        EnemyType::Strong,
        EnemyType::Armored,
        EnemyType::Heli,
        EnemyType::Jet,
    };
    constexpr int ICON_SIZE = 24;
    constexpr int ROW_H     = ICON_SIZE + 4;

    // bloc ancre en bas du panneau: toujours au meme endroit, jamais en conflit
    // avec les boutons et stats au-dessus
    const int block_h = LINE_HEIGHT + PADDING
                      + static_cast<int>(ORDER.size()) * ROW_H;
    const int y0 = panel_y + panel_h - block_h - PADDING;
    const int x  = panel_x + PADDING;

    draw_text(renderer, "Bestiaire :", x, y0, COLOR_WARN);

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    const int sep_y = y0 + LINE_HEIGHT + 1;
    SDL_RenderDrawLine(renderer.get(),
        panel_x + PADDING, sep_y, panel_x + panel_w - PADDING, sep_y);

    int row_y = y0 + LINE_HEIGHT + PADDING;
    for (const EnemyType type : ORDER) {
        if (const Texture* icon = sprite_provider_->enemy_sprite(type)) {
            SDL_Rect dst{x, row_y, ICON_SIZE, ICON_SIZE};
            SDL_RenderCopy(renderer.get(), icon->get(), nullptr, &dst);
        }

        const EnemyStats es  = Enemy::base_stats_of(type);
        const int        ty  = row_y + (ICON_SIZE - FONT_SIZE_SMALL) / 2;
        const int        name_x  = x + ICON_SIZE + PADDING;
        const int        stats_x = name_x + 54;

        std::ostringstream stats_line;
        stats_line << "PV " << fmt_int(es.hp) << "  " << fmt_int(es.speed) << "v";

        draw_text_small(renderer, enemy_label(type), name_x,  ty, COLOR_TEXT);
        draw_text_small(renderer, stats_line.str(),  stats_x, ty, COLOR_DIM);

        row_y += ROW_H;
    }
}

void HUD::draw_modifier_block(Renderer& renderer, Vec2 mouse,
                              int panel_x, int panel_y, int panel_w, int panel_h) const {
    // meme ancrage que dans bind()
    const int bestiary_y0 = panel_y + panel_h - BESTIARY_BLOCK_H - PADDING;
    const int y0          = bestiary_y0 - MODIFIER_BLOCK_H - PADDING;
    const int x           = panel_x + PADDING;

    // header : indique le mode courant
    const auto placing = partie_->placing_modifier();
    if (placing.has_value()) {
        draw_text(renderer,
                  "Pose " + modifier_label(*placing) + " :",
                  x, y0, COLOR_WARN);
        draw_text_small(renderer, "(clic-droit: annule)",
                        x, y0 + LINE_HEIGHT - 4, COLOR_DIM);
    } else {
        draw_text(renderer, "Modificateurs :", x, y0, COLOR_WARN);
    }

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    const int sep_y = y0 + LINE_HEIGHT + 1;
    SDL_RenderDrawLine(renderer.get(),
        panel_x + PADDING, sep_y, panel_x + panel_w - PADDING, sep_y);

    for (std::size_t i = 0; i < modifier_buttons_.size(); ++i) {
        const Button&      btn     = modifier_buttons_[i];
        const ModifierType type    = MODIFIER_ORDER[i];
        const int          cost    = partie_->next_modifier_cost(type);
        const bool         enabled = partie_->money() >= cost;
        const bool         hovered = btn.contains(mouse);
        btn.render(renderer, const_cast<Font&>(font_), hovered, enabled);

        // cout progressif affiche a droite du bouton (comme upgrade_button_)
        const SDL_Rect    r        = btn.rect();
        const std::string cost_str = std::to_string(cost) + " $";
        int cw = 0, ch = 0;
        TTF_SizeUTF8(font_.get(), cost_str.c_str(), &cw, &ch);
        draw_text(renderer, cost_str,
                  r.x + r.w - 6 - cw,
                  r.y + (r.h - ch) / 2,
                  enabled ? COLOR_WARN : COLOR_DIM);
    }
}

void HUD::draw_notifications(Renderer& renderer, int win_w, int win_h) const {
    // bande sous la zone map uniquement (x [0, win_w - SIDEBAR_W]), juste
    // au-dessus de la bottombar. La sidebar a droite n'est pas touchee.
    // Visible seulement quand il y a des notifs : la map reste degagee sinon.
    if (notifications_.empty()) return;

    SDL_Rect bar{
        0,
        win_h - BOTTOMBAR_H - NOTIF_BAR_H,
        win_w - SIDEBAR_W,
        NOTIF_BAR_H
    };
    draw_panel(renderer, bar, COLOR_PANEL);

    constexpr int LINE_H = FONT_SIZE_SMALL + 3;

    int y = bar.y + PADDING;
    for (auto it = notifications_.rbegin(); it != notifications_.rend(); ++it) {
        const Notification& n = *it;
        const float window    = std::min(n.initial, FADE_OUT_WINDOW);
        const float ratio     = (n.remaining < FADE_OUT_WINDOW)
                                ? n.remaining / window
                                : 1.0f;
        const Uint8 alpha     = static_cast<Uint8>(ratio * 235.0f);
        draw_text_small(renderer, n.text, PADDING, y, {235, 235, 235, alpha});
        y += LINE_H;
    }
}

void HUD::draw_bottom_bar(Renderer& renderer, int win_w, int win_h) const {
    SDL_Rect bar{0, win_h - BOTTOMBAR_H, win_w, BOTTOMBAR_H};
    draw_panel(renderer, bar, COLOR_PANEL);

    const std::string legend =
        "CLIC spot/bouton   FLECHES: spot   1-5: poser   6-8: modificateur   U: upgrade   "
        "ENTREE: vague   ESPACE: pause   ECHAP: quitter";
    draw_text_small(renderer, legend,
                    PADDING, win_h - BOTTOMBAR_H + PADDING, COLOR_DIM);
}

void HUD::draw_text_title(Renderer& r, const std::string& text,
                          int x, int y, SDL_Color color) const {
    render_text(r, title_font_.get(), text, x, y, color);
}

void HUD::draw_end_screen(Renderer& renderer, Vec2 mouse,
                          int win_w, int win_h) const {
    // overlay sombre : couvre game zone + sidebar, preserve topbar et bottombar
    SDL_Rect overlay{0, TOPBAR_H, win_w, win_h - TOPBAR_H - BOTTOMBAR_H};
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        COLOR_OVERLAY.r, COLOR_OVERLAY.g, COLOR_OVERLAY.b, COLOR_OVERLAY.a);
    SDL_RenderFillRect(renderer.get(), &overlay);

    // titre centre, couleur selon l'issue
    const bool won = (partie_->state() == Partie::State::Victory);
    const std::string title = won ? "VICTOIRE" : "DEFAITE";
    const SDL_Color   color = won ? COLOR_TITLE_WIN : COLOR_TITLE_LOSE;

    int tw = 0, th = 0;
    TTF_SizeUTF8(title_font_.get(), title.c_str(), &tw, &th);

    const int game_area_h = win_h - TOPBAR_H - BOTTOMBAR_H;
    const int center_x    = (win_w - SIDEBAR_W) / 2;
    const int center_y    = TOPBAR_H + game_area_h / 2;

    draw_text_title(renderer, title,
                    center_x - tw / 2,
                    center_y - th - 3 * PADDING,
                    color);

    // boutons : rejouer toujours actif, niveau suivant selon disponibilite
    const bool next_enabled = partie_->has_next_level();
    restart_button_.render(renderer, const_cast<Font&>(font_),
                           restart_button_.contains(mouse), true);
    next_level_button_.render(renderer, const_cast<Font&>(font_),
                              next_level_button_.contains(mouse), next_enabled);
}

void HUD::render(Renderer& renderer, Vec2 mouse_pos) const {
    int win_w = 0, win_h = 0;
    SDL_GetRendererOutputSize(renderer.get(), &win_w, &win_h);
    draw_top_bar      (renderer,            win_w);
    draw_right_panel  (renderer, mouse_pos, win_w, win_h);
    draw_notifications(renderer,            win_w, win_h);
    draw_bottom_bar   (renderer,            win_w, win_h);
}

void HUD::render_end_overlay(Renderer& renderer, Vec2 mouse_pos) const {
    int win_w = 0, win_h = 0;
    SDL_GetRendererOutputSize(renderer.get(), &win_w, &win_h);
    draw_end_screen(renderer, mouse_pos, win_w, win_h);
}

bool HUD::handle_click(Vec2 mouse_pos) {
    // boutons modificateurs : toujours accessibles, independants du spot selectionne
    for (std::size_t i = 0; i < modifier_buttons_.size(); ++i) {
        const Button& btn = modifier_buttons_[i];
        if (!btn.contains(mouse_pos)) continue;
        if (partie_->money() >= partie_->next_modifier_cost(MODIFIER_ORDER[i]))
            btn.trigger();
        return true;
    }

    const auto& spots = partie_->map().tower_spots();
    const std::size_t idx = partie_->selected_spot_index();
    if (idx >= spots.size()) return false;

    const Tower* tower = partie_->tower_at_spot(idx);
    const int    money = partie_->money();

    if (tower == nullptr) {
        for (std::size_t i = 0; i < place_buttons_.size(); ++i) {
            const Button& btn = place_buttons_[i];
            if (!btn.contains(mouse_pos)) continue;
            if (money < Tower::cost_of(PLACE_ORDER[i])) return true;
            btn.trigger();
            return true;
        }
    } else if (tower->can_upgrade()) {
        if (upgrade_button_.contains(mouse_pos)) {
            if (money >= tower->upgrade_cost()) upgrade_button_.trigger();
            return true;
        }
    }
    return false;
}

void HUD::handle_click_end(Vec2 mouse_pos) {
    if (restart_button_.contains(mouse_pos)) {
        restart_button_.trigger();
    } else if (next_level_button_.contains(mouse_pos)) {
        if (partie_->has_next_level()) next_level_button_.trigger();
    }
}
