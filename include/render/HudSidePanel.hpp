#ifndef HUD_SIDE_PANEL_HPP
#define HUD_SIDE_PANEL_HPP

#include "render/HudButton.hpp"
#include "render/HudActions.hpp"
#include "render/HudSpriteProviders.hpp"
#include "Vec2.hpp"

#include <SDL2/SDL.h>
#include <array>

class Renderer;
class Font;
class Partie;

/// @brief Panneau droit de la HUD : preview du spot selectionne (boutons
///        de pose + apercu stats si vide ; stats / barre XP / upgrade
///        si occupe), bloc modificateurs ancre en bas, bestiaire ancre
///        sous le bloc modificateurs.
class HudSidePanel {
public:
    static constexpr int MODIFIER_BUTTONS_N = 3;

    HudSidePanel(const Font& font, const Font& small_font);

    HudSidePanel(const HudSidePanel&) = delete;
    HudSidePanel& operator=(const HudSidePanel&) = delete;

    /// @brief Lie le panneau a la Partie + actions + sprite providers.
    ///        Re-appelable (calcule a nouveau les rects des boutons).
    void bind(const Partie& partie, HudActions actions,
              int win_w, int win_h,
              TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite);

    /// @brief Rendu complet du panneau. No-op si bind() n'a pas ete appele.
    void render(Renderer& renderer, Vec2 mouse, int win_w, int win_h) const;

    /// @brief Dispatch d'un clic en gameplay : modificateurs / pose /
    ///        upgrade. Retourne true si un bouton a consomme le clic.
    bool handle_click(Vec2 mouse);

private:
    void draw_bestiary       (Renderer&,
                              int panel_x, int panel_y,
                              int panel_w, int panel_h) const;
    void draw_modifier_block (Renderer&, Vec2 mouse,
                              int panel_x, int panel_y,
                              int panel_w, int panel_h) const;

    const Font&   font_;
    const Font&   small_font_;
    const Partie* partie_ = nullptr;

    HudActions    actions_;
    TowerSpriteFn tower_sprite_;
    EnemySpriteFn enemy_sprite_;

    std::array<HudButton, 5>                  place_buttons_;
    std::array<HudButton, MODIFIER_BUTTONS_N> modifier_buttons_;
    HudButton                                 upgrade_button_;
};

#endif
