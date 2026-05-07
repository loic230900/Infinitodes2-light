#ifndef HUD_HPP
#define HUD_HPP

#include "render/Font.hpp"
#include "render/HudActions.hpp"
#include "world/Modifier.hpp"
#include "world/Tower.hpp"
#include "world/Enemy.hpp"
#include "Vec2.hpp"
#include <SDL2/SDL.h>
#include <array>
#include <deque>
#include <functional>
#include <string>

class Renderer;
class Partie;
class Texture;

/// @brief Overlay argent/vies/vague + panneau spot + legende + boutons
///        contextuels (pose, upgrade, rejouer, niveau suivant).
class HUD {
public:
    static constexpr int SIDEBAR_W   = 220;
    static constexpr int TOPBAR_H    =  28;
    static constexpr int BOTTOMBAR_H =  26;
    static constexpr int NOTIF_BAR_H =  64;
    static constexpr std::size_t MAX_NOTIFICATIONS = 4;

    using TowerSpriteFn = std::function<const Texture*(TowerType)>;
    using EnemySpriteFn = std::function<const Texture*(EnemyType)>;

    explicit HUD(const std::string& font_path);

    HUD(const HUD&) = delete;
    HUD& operator=(const HUD&) = delete;

    /// @brief Lie la HUD a la simulation a observer + callbacks a declencher
    ///        + providers de sprites (lambdas non-proprietaires : la duree
    ///        de vie des Texture est garantie par l'appelant). Re-appelable
    ///        si on swappe la Scene plus tard (ex: editeur de cartes).
    void bind(const Partie& partie, HudActions actions,
              int window_width, int window_height,
              TowerSpriteFn tower_sprite, EnemySpriteFn enemy_sprite);

    /// @brief Rendu des panneaux normaux : topbar, sidebar, notifications,
    ///        bottombar. N'affiche pas l'ecran de fin (la EndScene appelle
    ///        render_end_overlay separement).
    void render(Renderer& renderer, Vec2 mouse_pos) const;

    /// @brief Rendu de l'overlay sombre + titre Victoire/Defaite + boutons
    ///        rejouer / niveau suivant. Appele par EndScene apres render().
    void render_end_overlay(Renderer& renderer, Vec2 mouse_pos) const;

    /// @brief Gestion d'un clic en mode gameplay : modificateurs, place,
    ///        upgrade. Retourne true si un bouton a consomme le clic.
    bool handle_click(Vec2 mouse_pos);

    /// @brief Gestion d'un clic en mode fin de partie : restart / niveau
    ///        suivant. Tout clic est consomme (ecran modal).
    void handle_click_end(Vec2 mouse_pos);

    /// @brief Ajoute un message dans la file.
    ///        Si la file est pleine, la plus vieille est ejectee.
    void push_notification(std::string text, float duration = 3.0f);

    /// @brief Decremente les timers, supprime les notifications expirees.
    ///        A appeler chaque frame depuis Game::run, pause et fin de partie incluses.
    void update(float delta);

    /// @brief Nombre de notifications actives (non expirees). Utile pour les tests.
    std::size_t notification_count() const;

private:
    class Button {
    public:
        Button() = default;
        Button(SDL_Rect rect, std::string label, std::function<void()> callback);

        bool contains(Vec2 point) const;
        void trigger() const;
        void render(Renderer& renderer, const Font& font, bool hovered, bool enabled) const;

        /// @brief Expose le rect fige en bind() pour positionner du
        ///        contenu relatif au bouton sans dupliquer le layout.
        SDL_Rect rect() const { return rect_; }

        /// @brief Attache une icone a afficher a gauche du libelle.
        ///        Non-proprietaire ; la duree de vie est garantie par l'appelant
        ///        (cache sprite de Game). nullptr = pas d'icone.
        void set_icon(const Texture* icon) { icon_ = icon; }

    private:
        SDL_Rect rect_ = {0, 0, 0, 0};
        std::string label_;
        std::function<void()> callback_;
        const Texture* icon_ = nullptr; ///< nullable, non-proprietaire
    };

    struct Notification {
        std::string text;
        float       remaining;  // secondes restantes avant expiration
        float       initial;    // duree totale ; sert au calcul du ratio de fade
    };

    void draw_panel      (Renderer&, SDL_Rect, SDL_Color) const;
    void draw_text       (Renderer&, const std::string&, int x, int y, SDL_Color) const;
    void draw_text_small (Renderer&, const std::string&, int x, int y, SDL_Color) const;
    void draw_text_title (Renderer&, const std::string&, int x, int y, SDL_Color) const;

    void draw_top_bar     (Renderer&, int win_w) const;
    void draw_right_panel (Renderer&, Vec2 mouse, int win_w, int win_h) const;
    void draw_bottom_bar  (Renderer&, int win_w, int win_h) const;
    void draw_end_screen  (Renderer&, Vec2 mouse, int win_w, int win_h) const;
    void draw_notifications(Renderer&, int win_w, int win_h) const;

    /// @brief Bloc bestiaire: 6 lignes (icone + nom + PV/Vit),
    ///        ancre en bas du panneau.
    void draw_bestiary(Renderer&,
                       int panel_x, int panel_y, int panel_w, int panel_h) const;

    /// @brief Bloc modificateurs: 3 boutons de placement,
    ///        ancre juste au-dessus du bestiaire.
    void draw_modifier_block(Renderer&, Vec2 mouse,
                             int panel_x, int panel_y, int panel_w, int panel_h) const;

    static constexpr int FONT_SIZE        = 14;
    static constexpr int FONT_SIZE_SMALL  = 11;
    static constexpr int FONT_SIZE_TITLE  = 32;
    static constexpr int LINE_HEIGHT      = 18;
    static constexpr int PADDING          =  6;
    static constexpr int COUNTDOWN_BAR_H  =  4;
    static constexpr int BUTTON_H         = 22;
    static constexpr int BUTTON_SPACING   =  4;

    // hauteurs des blocs ancres en bas du panneau (utilises dans bind() et draw_*)
    static constexpr int BESTIARY_ROWS    = 6;
    static constexpr int BESTIARY_ROW_H   = 28;   // ICON_SIZE(24) + 4
    static constexpr int BESTIARY_BLOCK_H = LINE_HEIGHT + PADDING + BESTIARY_ROWS * BESTIARY_ROW_H;
    static constexpr int MODIFIER_BUTTONS = 3;
    static constexpr int MODIFIER_BLOCK_H = LINE_HEIGHT + PADDING
                                          + MODIFIER_BUTTONS * (BUTTON_H + BUTTON_SPACING);

    static constexpr float FADE_OUT_WINDOW = 1.0f;  // derniere seconde: fade progressif

    Font font_;
    Font small_font_;
    Font title_font_;

    std::array<Button, 5>              place_buttons_;
    std::array<Button, MODIFIER_BUTTONS> modifier_buttons_;
    Button                             upgrade_button_;
    Button                             restart_button_;
    Button                             next_level_button_;

    std::deque<Notification> notifications_;

    const Partie* partie_ = nullptr;  // observation (lecture seule)
    TowerSpriteFn tower_sprite_;
    EnemySpriteFn enemy_sprite_;
    HudActions    actions_;
};

#endif
