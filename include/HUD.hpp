#ifndef HUD_HPP
#define HUD_HPP

#include "Font.hpp"
#include "Vec2.hpp"
#include <SDL2/SDL.h>
#include <array>
#include <functional>
#include <string>

class Renderer;
class Game;

/// @brief Overlay argent/vies/vague + panneau spot + legende touches, avec
///        boutons cliquables pour la pose et l'upgrade.
///        La HUD observe Game via const Game& pour le rendu, et recoit une
///        reference mutable a Game dans bind() pour brancher les callbacks.
class HUD {
public:
    /// @brief Dimensions de layout (autorite: source unique pour Game)
    static constexpr int SIDEBAR_W   = 220;
    static constexpr int TOPBAR_H    =  28;
    static constexpr int BOTTOMBAR_H =  26;

    /// @brief Charge les deux polices
    /// @param font_path Chemin vers un fichier .ttf
    /// @throws std::runtime_error si la police ne peut pas etre chargee
    explicit HUD(const std::string& font_path);

    HUD(const HUD&) = delete;
    HUD& operator=(const HUD&) = delete;

    /// @brief Branche les callbacks des boutons sur une instance Game et
    ///        calcule leur position d'ecran. A appeler une fois avant la boucle.
    /// @param game Instance cible des actions (doit vivre >= duree de la HUD)
    /// @param window_width  Largeur fenetre en pixels
    /// @param window_height Hauteur fenetre en pixels
    void bind(Game& game, int window_width, int window_height);

    /// @brief Dessine les trois bandeaux et les boutons contextuels
    /// @param renderer  Renderer actif
    /// @param game      Instance observee (lecture seule)
    /// @param mouse_pos Position souris en coord. fenetre (pour le hover)
    void render(Renderer& renderer, const Game& game, Vec2 mouse_pos) const;

    /// @brief Traite un clic souris: declenche le bouton sous le curseur si
    ///        l'action est applicable au contexte courant.
    /// @return true si un bouton a ete declenche (le clic est "consomme")
    bool handle_click(Vec2 mouse_pos, const Game& game);

private:
    /// @brief Bouton UI: rectangle + label + callback. private:
    ///        n'a de sens qu'au sein de la HUD.
    class Button {
    public:
        Button() = default;
        Button(SDL_Rect rect, std::string label, std::function<void()> callback);

        /// @brief Vrai si le point est dans le rectangle du bouton
        bool contains(Vec2 point) const;

        /// @brief Execute le callback (no-op si non initialise)
        void trigger() const;

        /// @brief Dessine le bouton ; hovered eclaircit le fond, disabled grise le texte
        void render(Renderer& renderer, Font& font,
                    bool hovered, bool enabled) const;

    private:
        SDL_Rect rect_ = {0, 0, 0, 0};
        std::string label_;
        std::function<void()> callback_;
    };

    // helpers de dessin (text/panneaux)
    void draw_panel(Renderer&, SDL_Rect, SDL_Color) const;
    void draw_text      (Renderer&, const std::string&, int x, int y, SDL_Color) const;
    void draw_text_small(Renderer&, const std::string&, int x, int y, SDL_Color) const;

    void draw_top_bar    (Renderer&, const Game&,             int win_w) const;
    void draw_right_panel(Renderer&, const Game&, Vec2 mouse, int win_w, int win_h) const;
    void draw_bottom_bar (Renderer&,                          int win_w, int win_h) const;

    // layout fixe 
    static constexpr int FONT_SIZE        = 14;
    static constexpr int FONT_SIZE_SMALL  = 11;
    static constexpr int LINE_HEIGHT      = 18;
    static constexpr int PADDING          =  6;
    static constexpr int COUNTDOWN_BAR_H  =  4;
    static constexpr int BUTTON_H         = 22;
    static constexpr int BUTTON_SPACING   =  4;

    Font font_;
    Font small_font_;

    // boutons contextuels: 5 poses + 1 upgrade. Rects remplis par bind().
    // array plutot que vector : taille connue a la compilation (5 types).
    std::array<Button, 5> place_buttons_;
    Button                upgrade_button_;
};

#endif
