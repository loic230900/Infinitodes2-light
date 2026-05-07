#include "render/HudSidePanel.hpp"
#include "render/HudInternal.hpp"
#include "render/Renderer.hpp"
#include "render/Font.hpp"
#include "render/Texture.hpp"
#include "render/HUD.hpp"
#include "world/Partie.hpp"
#include "world/Map.hpp"
#include "world/Tower.hpp"
#include "world/Modifier.hpp"
#include "world/Enemy.hpp"

#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>

namespace {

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

constexpr std::array<EnemyType, 6> BESTIARY_ORDER = {
    EnemyType::Regular,
    EnemyType::Fast,
    EnemyType::Strong,
    EnemyType::Armored,
    EnemyType::Heli,
    EnemyType::Jet,
};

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

std::string modifier_label(ModifierType t) {
    switch (t) {
        case ModifierType::Damage:      return "Boost Degats";
        case ModifierType::Range:       return "Boost Portee";
        case ModifierType::AttackSpeed: return "Boost Cadence";
    }
    return "?";
}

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

// formatage des stats: entier arrondi pour dmg/rng/proj_speed,
// 1 decimale pour attck_speed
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

HudSidePanel::HudSidePanel(const Font& font, const Font& small_font)
    : font_      (font)
    , small_font_(small_font)
{}

void HudSidePanel::bind(const Partie& partie, HudActions actions,
                        int win_w, int win_h,
                        TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite) {
    partie_       = &partie;
    actions_      = std::move(actions);
    tower_sprite_ = std::move(tower_sprite);
    enemy_sprite_ = std::move(enemy_sprite);

    const int panel_x = win_w - HUD::SIDEBAR_W;
    const int btn_x   = panel_x + HUD::PADDING;
    const int btn_w   = HUD::SIDEBAR_W - 2 * HUD::PADDING;

    const int place_y_base = HUD::TOPBAR_H + HUD::PADDING + 3 * HUD::LINE_HEIGHT;
    for (std::size_t i = 0; i < PLACE_ORDER.size(); ++i) {
        const TowerType type = PLACE_ORDER[i];
        SDL_Rect rect{
            btn_x,
            place_y_base + static_cast<int>(i) * (HUD::BUTTON_H + HUD::BUTTON_SPACING),
            btn_w, HUD::BUTTON_H
        };
        std::ostringstream label;
        label << (i + 1) << ". " << tower_label(type)
              << " : " << Tower::cost_of(type) << " $";
        place_buttons_[i] = HudButton(rect, label.str(),
            [this, type] { if (actions_.place_tower) actions_.place_tower(type); });
        if (tower_sprite_) place_buttons_[i].set_icon(tower_sprite_(type));
    }

    // 4 stats + 2 lignes XP (kills + palier) => bouton pousse a 9*LH
    const int upgrade_y = HUD::TOPBAR_H + HUD::PADDING
                        + 9 * HUD::LINE_HEIGHT + HUD::PADDING;
    SDL_Rect up_rect{btn_x, upgrade_y, btn_w, HUD::BUTTON_H};
    upgrade_button_ = HudButton(up_rect, "U : upgrade",
        [this] { if (actions_.upgrade_tower) actions_.upgrade_tower(); });

    // boutons modificateurs : ancres juste au-dessus du bestiaire
    const int panel_y      = HUD::TOPBAR_H;
    const int panel_h      = win_h - HUD::TOPBAR_H - HUD::BOTTOMBAR_H;
    const int bestiary_y0  = panel_y + panel_h - HUD::BESTIARY_BLOCK_H - HUD::PADDING;
    const int mods_y_base  = bestiary_y0 - HUD::MODIFIER_BLOCK_H - HUD::PADDING;
    for (std::size_t i = 0; i < MODIFIER_ORDER.size(); ++i) {
        const ModifierType type = MODIFIER_ORDER[i];
        SDL_Rect rect{
            btn_x,
            mods_y_base + HUD::LINE_HEIGHT + HUD::PADDING
                + static_cast<int>(i) * (HUD::BUTTON_H + HUD::BUTTON_SPACING),
            btn_w, HUD::BUTTON_H
        };
        std::ostringstream label;
        label << (i + 6) << ". " << modifier_label(type);   // cout dessine dynamiquement
        modifier_buttons_[i] = HudButton(rect, label.str(),
            [this, type] {
                if (actions_.start_place_modifier) actions_.start_place_modifier(type);
            });
    }
}

void HudSidePanel::render(Renderer& renderer, Vec2 mouse,
                          int win_w, int win_h) const {
    if (partie_ == nullptr) return;

    SDL_Rect panel{
        win_w - HUD::SIDEBAR_W, HUD::TOPBAR_H,
        HUD::SIDEBAR_W, win_h - HUD::TOPBAR_H - HUD::BOTTOMBAR_H
    };
    hud::draw_panel(renderer, panel, hud::COLOR_PANEL);

    const auto& spots = partie_->map().tower_spots();
    const std::size_t idx = partie_->selected_spot_index();
    if (idx >= spots.size()) {
        draw_modifier_block(renderer, mouse,
                            panel.x, panel.y, HUD::SIDEBAR_W, panel.h);
        draw_bestiary(renderer, panel.x, panel.y, HUD::SIDEBAR_W, panel.h);
        return;
    }

    const int x = panel.x + HUD::PADDING;
    int       y = panel.y + HUD::PADDING;

    hud::render_text(renderer, font_.get(),
                     "Spot selectionne", x, y, hud::COLOR_WARN);
    y += HUD::LINE_HEIGHT;

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        hud::COLOR_BORDER.r, hud::COLOR_BORDER.g,
        hud::COLOR_BORDER.b, hud::COLOR_BORDER.a);
    SDL_RenderDrawLine(renderer.get(),
        panel.x + HUD::PADDING,                  y,
        panel.x + HUD::SIDEBAR_W - HUD::PADDING, y);
    y += HUD::PADDING + 2;

    const Tower* tower = partie_->tower_at_spot(idx);
    const int    money = partie_->money();

    if (tower == nullptr) {
        hud::render_text(renderer, font_.get(),
                         "Vide - couts :", x, y, hud::COLOR_DIM);

        for (std::size_t i = 0; i < place_buttons_.size(); ++i) {
            const HudButton& btn     = place_buttons_[i];
            const bool       enabled = money >= Tower::cost_of(PLACE_ORDER[i]);
            const bool       hovered = btn.contains(mouse);
            btn.render(renderer, font_, hovered, enabled);
        }

        // preview des stats du type survole, sous les boutons.
        // Apparait uniquement au hover pour ne pas bruiter quand la
        // souris n'est nulle part.
        const auto hovered_it = std::find_if(place_buttons_.begin(), place_buttons_.end(),
            [mouse](const HudButton& b) { return b.contains(mouse); });
        if (hovered_it != place_buttons_.end()) {
            const std::size_t hi = static_cast<std::size_t>(
                std::distance(place_buttons_.begin(), hovered_it));
            const TowerType   ht = PLACE_ORDER[hi];
            const TowerStats  hs = Tower::base_stats_of(ht);

            // y-base = juste sous les 5 boutons de pose, aligne avec
            // les positions figees dans bind()
            int py = HUD::TOPBAR_H + HUD::PADDING + 3 * HUD::LINE_HEIGHT
                   + static_cast<int>(place_buttons_.size())
                     * (HUD::BUTTON_H + HUD::BUTTON_SPACING) + HUD::PADDING;

            hud::render_text(renderer, font_.get(),
                "Apercu : " + tower_label(ht),
                x, py, hud::COLOR_WARN);                                  py += HUD::LINE_HEIGHT;
            hud::render_text(renderer, font_.get(),
                "Degats : "     + fmt_int(hs.damage),
                x, py, hud::COLOR_DIM);                                   py += HUD::LINE_HEIGHT;
            hud::render_text(renderer, font_.get(),
                "Portee : "     + fmt_int(hs.range),
                x, py, hud::COLOR_DIM);                                   py += HUD::LINE_HEIGHT;
            hud::render_text(renderer, font_.get(),
                "Cadence : "    + fmt_rate(hs.attack_speed) + "/s",
                x, py, hud::COLOR_DIM);                                   py += HUD::LINE_HEIGHT;
            hud::render_text(renderer, font_.get(),
                "Vit. proj. : " + fmt_int(hs.projectile_speed),
                x, py, hud::COLOR_DIM);
        }
    } else {
        std::ostringstream header;
        header << tower_label(tower->type()) << "  niv." << tower->upgrade_level();
        hud::render_text(renderer, font_.get(), header.str(), x, y, hud::COLOR_TEXT);
        y += HUD::LINE_HEIGHT;

        const TowerStats cur = tower->effective_stats();
        const bool       upg = tower->can_upgrade();
        const TowerStats nx  = upg ? tower->next_level_effective_stats() : cur;

        // colonne preview : "-> N" aligne a droite du panneau,
        // COLOR_WARN pour attirer l'oeil sur le gain apporte
        const int preview_x = panel.x + HUD::SIDEBAR_W - HUD::PADDING - 70;

        auto draw_stat = [&](const std::string& label,
                             const std::string& cur_val,
                             const std::string& nx_val,
                             bool changed) {
            hud::render_text(renderer, font_.get(),
                label + " : " + cur_val, x, y, hud::COLOR_DIM);
            if (upg && changed) {
                hud::render_text(renderer, font_.get(),
                    "-> " + nx_val, preview_x, y, hud::COLOR_WARN);
            }
            y += HUD::LINE_HEIGHT;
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
                hud::render_text(renderer, font_.get(),
                    line.str(), x, y, hud::COLOR_MONEY);
                y += HUD::LINE_HEIGHT;
            }
        }

        // bloc XP : compteur kills + barre de progression + label prochain palier
        {
            const int xp_cur = tower->xp();
            const int tier   = tower->current_tier();

            std::ostringstream xp_line;
            xp_line << "Kills : " << xp_cur;
            hud::render_text(renderer, font_.get(),
                xp_line.str(), x, y, hud::COLOR_DIM);

            if (tier < Tower::MAX_TIER) {
                const int next_seuil = Tower::XP_TIER_THRESHOLDS[tier];
                const int prev_seuil = (tier == 0)
                                       ? 0
                                       : Tower::XP_TIER_THRESHOLDS[tier - 1];
                const int   seg_total = next_seuil - prev_seuil;
                const int   seg_done  = xp_cur - prev_seuil;
                const float ratio     = static_cast<float>(seg_done)
                                      / static_cast<float>(seg_total);

                const int bar_x = panel.x + HUD::SIDEBAR_W - HUD::PADDING - 80;
                const int bar_y = y + (HUD::LINE_HEIGHT - 6) / 2;
                SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(),
                    hud::COLOR_BORDER.r, hud::COLOR_BORDER.g,
                    hud::COLOR_BORDER.b, 200);
                SDL_Rect bg{bar_x, bar_y, 80, 6};
                SDL_RenderFillRect(renderer.get(), &bg);
                SDL_SetRenderDrawColor(renderer.get(),
                    hud::COLOR_WARN.r, hud::COLOR_WARN.g, hud::COLOR_WARN.b, 220);
                SDL_Rect fg{bar_x, bar_y, static_cast<int>(80.0f * ratio), 6};
                SDL_RenderFillRect(renderer.get(), &fg);
                y += HUD::LINE_HEIGHT;

                std::ostringstream tier_line;
                tier_line << "Palier " << (tier + 1) << " a " << next_seuil << " kills";
                hud::render_text(renderer, font_.get(),
                    tier_line.str(), x, y, hud::COLOR_DIM);
                y += HUD::LINE_HEIGHT;
            } else {
                y += HUD::LINE_HEIGHT;
                hud::render_text(renderer, font_.get(),
                    "Palier max", x, y, hud::COLOR_WARN);
                y += HUD::LINE_HEIGHT;
            }
        }

        if (upg) {
            const bool enabled = money >= tower->upgrade_cost();
            const bool hovered = upgrade_button_.contains(mouse);
            upgrade_button_.render(renderer, font_, hovered, enabled);

            // cout a droite dans le rect du bouton, centre verticalement.
            // Superpose le rendu standard : libelle a gauche en TEXT/DIM,
            // cout en WARN/DIM selon si le joueur peut se le permettre.
            const SDL_Rect ub = upgrade_button_.rect();
            const std::string cost_str = std::to_string(tower->upgrade_cost()) + " $";
            int cw = 0, ch = 0;
            TTF_SizeUTF8(font_.get(), cost_str.c_str(), &cw, &ch);
            hud::render_text(renderer, font_.get(), cost_str,
                ub.x + ub.w - 6 - cw,
                ub.y + (ub.h - ch) / 2,
                enabled ? hud::COLOR_WARN : hud::COLOR_DIM);
        } else {
            hud::render_text(renderer, font_.get(),
                "Niveau max", x, y, hud::COLOR_WARN);
        }
    }

    draw_modifier_block(renderer, mouse, panel.x, panel.y, HUD::SIDEBAR_W, panel.h);
    draw_bestiary      (renderer,        panel.x, panel.y, HUD::SIDEBAR_W, panel.h);
}

void HudSidePanel::draw_bestiary(Renderer& renderer,
                                 int panel_x, int panel_y,
                                 int panel_w, int panel_h) const {
    constexpr int ICON_SIZE = 24;
    constexpr int ROW_H     = ICON_SIZE + 4;

    // bloc ancre en bas du panneau : toujours au meme endroit, jamais en
    // conflit avec les boutons et stats au-dessus
    const int block_h = HUD::LINE_HEIGHT + HUD::PADDING
                      + static_cast<int>(BESTIARY_ORDER.size()) * ROW_H;
    const int y0 = panel_y + panel_h - block_h - HUD::PADDING;
    const int x  = panel_x + HUD::PADDING;

    hud::render_text(renderer, font_.get(),
                     "Bestiaire :", x, y0, hud::COLOR_WARN);

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        hud::COLOR_BORDER.r, hud::COLOR_BORDER.g,
        hud::COLOR_BORDER.b, hud::COLOR_BORDER.a);
    const int sep_y = y0 + HUD::LINE_HEIGHT + 1;
    SDL_RenderDrawLine(renderer.get(),
        panel_x + HUD::PADDING, sep_y,
        panel_x + panel_w - HUD::PADDING, sep_y);

    int row_y = y0 + HUD::LINE_HEIGHT + HUD::PADDING;
    for (const EnemyType type : BESTIARY_ORDER) {
        const Texture* icon = enemy_sprite_ ? enemy_sprite_(type) : nullptr;
        if (icon) {
            SDL_Rect dst{x, row_y, ICON_SIZE, ICON_SIZE};
            SDL_RenderCopy(renderer.get(), icon->get(), nullptr, &dst);
        }

        const EnemyStats es      = Enemy::base_stats_of(type);
        const int        ty      = row_y + (ICON_SIZE - HUD::FONT_SIZE_SMALL) / 2;
        const int        name_x  = x + ICON_SIZE + HUD::PADDING;
        const int        stats_x = name_x + 54;

        std::ostringstream stats_line;
        stats_line << "PV " << fmt_int(es.hp) << "  " << fmt_int(es.speed) << "v";

        hud::render_text(renderer, small_font_.get(),
            enemy_label(type), name_x, ty, hud::COLOR_TEXT);
        hud::render_text(renderer, small_font_.get(),
            stats_line.str(),  stats_x, ty, hud::COLOR_DIM);

        row_y += ROW_H;
    }
}

void HudSidePanel::draw_modifier_block(Renderer& renderer, Vec2 mouse,
                                       int panel_x, int panel_y,
                                       int panel_w, int panel_h) const {
    // meme ancrage que dans bind()
    const int bestiary_y0 = panel_y + panel_h - HUD::BESTIARY_BLOCK_H - HUD::PADDING;
    const int y0          = bestiary_y0 - HUD::MODIFIER_BLOCK_H - HUD::PADDING;
    const int x           = panel_x + HUD::PADDING;

    // header : indique le mode courant
    const auto placing = partie_->placing_modifier();
    if (placing.has_value()) {
        hud::render_text(renderer, font_.get(),
            "Pose " + modifier_label(*placing) + " :",
            x, y0, hud::COLOR_WARN);
        hud::render_text(renderer, small_font_.get(),
            "(clic-droit: annule)",
            x, y0 + HUD::LINE_HEIGHT - 4, hud::COLOR_DIM);
    } else {
        hud::render_text(renderer, font_.get(),
            "Modificateurs :", x, y0, hud::COLOR_WARN);
    }

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(),
        hud::COLOR_BORDER.r, hud::COLOR_BORDER.g,
        hud::COLOR_BORDER.b, hud::COLOR_BORDER.a);
    const int sep_y = y0 + HUD::LINE_HEIGHT + 1;
    SDL_RenderDrawLine(renderer.get(),
        panel_x + HUD::PADDING, sep_y,
        panel_x + panel_w - HUD::PADDING, sep_y);

    for (std::size_t i = 0; i < modifier_buttons_.size(); ++i) {
        const HudButton&   btn     = modifier_buttons_[i];
        const ModifierType type    = MODIFIER_ORDER[i];
        const int          cost    = partie_->next_modifier_cost(type);
        const bool         enabled = partie_->money() >= cost;
        const bool         hovered = btn.contains(mouse);
        btn.render(renderer, font_, hovered, enabled);

        // cout progressif affiche a droite du bouton (comme upgrade_button_)
        const SDL_Rect    r        = btn.rect();
        const std::string cost_str = std::to_string(cost) + " $";
        int cw = 0, ch = 0;
        TTF_SizeUTF8(font_.get(), cost_str.c_str(), &cw, &ch);
        hud::render_text(renderer, font_.get(), cost_str,
            r.x + r.w - 6 - cw,
            r.y + (r.h - ch) / 2,
            enabled ? hud::COLOR_WARN : hud::COLOR_DIM);
    }
}

bool HudSidePanel::handle_click(Vec2 mouse) {
    if (partie_ == nullptr) return false;

    // boutons modificateurs : toujours accessibles, independants du spot selectionne
    for (std::size_t i = 0; i < modifier_buttons_.size(); ++i) {
        const HudButton& btn = modifier_buttons_[i];
        if (!btn.contains(mouse)) continue;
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
            const HudButton& btn = place_buttons_[i];
            if (!btn.contains(mouse)) continue;
            if (money < Tower::cost_of(PLACE_ORDER[i])) return true;
            btn.trigger();
            return true;
        }
    } else if (tower->can_upgrade()) {
        if (upgrade_button_.contains(mouse)) {
            if (money >= tower->upgrade_cost()) upgrade_button_.trigger();
            return true;
        }
    }
    return false;
}
