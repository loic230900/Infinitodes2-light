#ifndef HUD_SIDE_PANEL_HPP
#define HUD_SIDE_PANEL_HPP

#include "render/HudButton.hpp"
#include "render/HudActions.hpp"
#include "Vec2.hpp"

#include <SDL2/SDL.h>
#include <array>

class Renderer;
class Font;
class Partie;

/// @brief Panneau droit : preview du spot selectionne (boutons de pose
///        + apercu stats si vide ; stats / barre XP / upgrade si occupe),
///        bloc modificateurs ancre en bas, bestiaire en dessous.
class HudSidePanel {
public:
    static constexpr int MODIFIER_BUTTONS_N = 3;

    HudSidePanel(const Font& font, const Font& small_font);

    HudSidePanel(const HudSidePanel&) = delete;
    HudSidePanel& operator=(const HudSidePanel&) = delete;

    /// @brief Recalcule les rects des boutons en fonction de la taille fenetre.
    void bind(const Partie& partie, HudActions actions,
              int win_w, int win_h,
              TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite);

    void render(Renderer& renderer, Vec2 mouse, int win_w, int win_h) const;

    /// @brief Retourne true si un bouton a consomme le clic.
    bool handle_click(Vec2 mouse);

private:
    void draw_bestiary(Renderer&,
                       int panel_x, int panel_y,
                       int panel_w, int panel_h) const;
    void draw_modifier_block(Renderer&, Vec2 mouse,
                             int panel_x, int panel_y,
                             int panel_w, int panel_h) const;
    void draw_empty_spot(Renderer&, Vec2 mouse,
                         int x, int y, int money) const;
    void draw_occupied_spot(Renderer&, Vec2 mouse,
                            const Tower& tower, int panel_x,
                            int x, int y, int money) const;

    // sous-blocs de draw_occupied_spot ; chacun retourne le nouveau y
    // sauf draw_upgrade_button qui termine la sequence
    int draw_tower_header(Renderer&, const Tower& tower, int x, int y) const;
    int draw_stats_table(Renderer&, const Tower& tower, int panel_x,
                         int x, int y) const;
    int draw_xp_block(Renderer&, const Tower& tower, int panel_x,
                      int x, int y) const;
    void draw_upgrade_button(Renderer&, Vec2 mouse, const Tower& tower,
                             int x, int y, int money) const;

    const Font& font_;
    const Font& small_font_;
    const Partie* partie_ = nullptr;

    HudActions actions_;
    TowerSpriteFn tower_sprite_;
    EnemySpriteFn enemy_sprite_;

    std::array<HudButton, 5> place_buttons_;
    std::array<HudButton, MODIFIER_BUTTONS_N> modifier_buttons_;
    HudButton upgrade_button_;
};

#endif
