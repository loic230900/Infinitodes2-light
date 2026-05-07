#ifndef HUD_HPP
#define HUD_HPP

#include "render/Font.hpp"
#include "render/HudActions.hpp"
#include "render/HudSpriteProviders.hpp"
#include "render/HudTopBar.hpp"
#include "render/HudSidePanel.hpp"
#include "render/HudBottomBar.hpp"
#include "render/HudEndOverlay.hpp"
#include "Vec2.hpp"

#include <cstddef>
#include <deque>
#include <string>

class Renderer;
class Partie;

/// @brief Facade de la HUD : compose les sous-modules par zone d'ecran
///        (topbar, sidepanel, bottombar, endoverlay), garde la file des
///        notifications. Possede les 3 fonts partagees, distribuees aux
///        sous-modules par reference const. bind() est re-appelable si la
///        Scene change.
class HUD {
public:
    static constexpr int SIDEBAR_W = 220;
    static constexpr int TOPBAR_H = 28;
    static constexpr int BOTTOMBAR_H = 26;
    static constexpr int NOTIF_BAR_H = 64;
    static constexpr int PADDING = 6;
    static constexpr int LINE_HEIGHT = 18;
    static constexpr int BUTTON_H = 22;
    static constexpr int BUTTON_SPACING = 4;
    static constexpr int COUNTDOWN_BAR_H = 4;
    static constexpr int FONT_SIZE_SMALL = 11;

    // hauteurs des blocs ancres en bas du panneau (utilises dans
    // HudSidePanel::bind pour positionner les boutons modificateurs)
    static constexpr int BESTIARY_ROWS = 6;
    static constexpr int BESTIARY_ROW_H = 28;   // ICON_SIZE(24) + 4
    static constexpr int BESTIARY_BLOCK_H =
        LINE_HEIGHT + PADDING + BESTIARY_ROWS * BESTIARY_ROW_H;
    static constexpr int MODIFIER_BUTTONS = 3;
    static constexpr int MODIFIER_BLOCK_H =
        LINE_HEIGHT + PADDING + MODIFIER_BUTTONS * (BUTTON_H + BUTTON_SPACING);

    static constexpr std::size_t MAX_NOTIFICATIONS = 4;

    explicit HUD(const std::string& font_path);

    HUD(const HUD&) = delete;
    HUD& operator=(const HUD&) = delete;

    /// @brief Re-appelable si on swappe la Scene plus tard (ex: editeur).
    void bind(const Partie& partie, HudActions actions,
              int window_width, int window_height,
              TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite);

    /// @brief Topbar + sidebar + notifications + bottombar. Pas l'ecran de fin.
    void render(Renderer& renderer, Vec2 mouse_pos) const;

    /// @brief Overlay sombre + titre + boutons rejouer / niveau suivant.
    ///        Appele par EndScene apres render().
    void render_end_overlay(Renderer& renderer, Vec2 mouse_pos) const;

    /// @brief Mode gameplay : modificateurs / pose / upgrade.
    ///        Retourne true si un bouton a consomme le clic.
    bool handle_click(Vec2 mouse_pos);

    /// @brief Mode fin de partie : tout clic est consomme (ecran modal).
    void handle_click_end(Vec2 mouse_pos);

    /// @brief File pleine -> ejecte la plus vieille notification.
    void push_notification(std::string text, float duration = 3.0f);

    void update(float delta);

    std::size_t notification_count() const;

private:
    struct Notification {
        std::string text;
        float       remaining;  // secondes restantes avant expiration
        float       initial;    // duree totale, sert au calcul du fade
    };

    void draw_notifications(Renderer&, int win_w, int win_h) const;

    static constexpr int FONT_SIZE = 14;
    static constexpr int FONT_SIZE_TITLE = 32;
    static constexpr float FADE_OUT_WINDOW = 1.0f;  // derniere seconde : fade

    Font font_;
    Font small_font_;
    Font title_font_;

    HudTopBar     topbar_;
    HudSidePanel  sidepanel_;
    HudBottomBar  bottombar_;
    HudEndOverlay endoverlay_;

    std::deque<Notification> notifications_;
};

#endif
