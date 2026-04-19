#ifndef HUD_HPP
#define HUD_HPP

#include "Font.hpp"
#include <SDL2/SDL.h>
#include <string>

class Renderer;
class Game;

/// @brief Overlay en lecture seule : bandeaux argent/vies/vague, info spot, legende touches.
///        La HUD observe l'etat du jeu via const Game& sans le posseder.
class HUD {
public:
    /// @brief Dimensions de layout exposees pour que Game calcule la taille de fenetre.
    ///        HUD est l'autorite de layout : toute modification ici se repercute sur la fenetre.
    static constexpr int SIDEBAR_W   = 220;
    static constexpr int TOPBAR_H    =  28;
    static constexpr int BOTTOMBAR_H =  26;

    /// @brief Charge les deux polices (corps + legende) utilisees par la HUD
    /// @param font_path Chemin vers un fichier .ttf
    /// @throws std::runtime_error si la police ne peut pas etre chargee
    explicit HUD(const std::string& font_path);

    // composition par valeur dans Game : non copiable
    HUD(const HUD&) = delete;
    HUD& operator=(const HUD&) = delete;

    /// @brief Dessine les trois bandeaux par-dessus le rendu existant
    /// @param renderer Renderer SDL deja actif pour la frame courante
    /// @param game Instance observee pour lire argent, vies, vague, spot selectionne
    void render(Renderer& renderer, const Game& game) const;

private:
    void draw_panel(Renderer& renderer, SDL_Rect rect, SDL_Color color) const;
    void draw_text      (Renderer&, const std::string&, int x, int y, SDL_Color) const;
    void draw_text_small(Renderer&, const std::string&, int x, int y, SDL_Color) const;

    // win_w / win_h obtenus une fois dans render() via SDL_GetRendererOutputSize
    void draw_top_bar    (Renderer&, const Game&, int win_w) const;
    void draw_right_panel(Renderer&, const Game&, int win_w, int win_h) const;
    void draw_bottom_bar (Renderer&,              int win_w, int win_h) const;

    static constexpr int FONT_SIZE        = 14;
    static constexpr int FONT_SIZE_SMALL  = 11;
    static constexpr int LINE_HEIGHT      = 18;
    static constexpr int PADDING          =  6;
    static constexpr int COUNTDOWN_BAR_H  =  4;

    Font font_;
    Font small_font_;
};

#endif
