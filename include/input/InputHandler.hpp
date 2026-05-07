#ifndef INPUTHANDLER_HPP
#define INPUTHANDLER_HPP

#include "Vec2.hpp"
#include <SDL2/SDL.h>
#include <unordered_set>

/// @brief Centralise le polling des evenements SDL et expose
///        les touches pressees pendant la frame courante, ainsi que
///        la position du curseur et les clics souris.
class InputHandler {
public:
    InputHandler() = default;

    /// @brief Poll tous les evenements accumules depuis le dernier appel
    ///        et reinitialise les flags de la frame (touches + clics souris).
    ///        La position souris reste memorisee entre frames.
    void poll();

    /// @brief Vrai si l'utilisateur veut quitter (croix, Echap)
    bool quit_requested() const;

    /// @brief Vrai si la touche vient d'etre pressee pendant cette frame
    /// @param code Scancode SDL
    bool pressed(SDL_Scancode code) const;

    /// @brief Derniere position connue du curseur en coordonnees fenetre
    Vec2 mouse_position() const;

    /// @brief Vrai si le bouton gauche vient d'etre enfonce cette frame (bord montant)
    bool mouse_clicked() const;

    /// @brief Vrai si le bouton droit vient d'etre enfonce cette frame (bord montant)
    bool mouse_right_clicked() const;

    /// @brief Etat instantane du bouton gauche (pour le drag-paint).
    ///        Lit SDL_GetMouseState au lieu d'un flag de frame.
    bool mouse_left_held() const;

private:
    bool quit_ = false;
    std::unordered_set<SDL_Scancode> pressed_this_frame_;

    Vec2 mouse_pos_{};
    bool left_click_this_frame_  = false;
    bool right_click_this_frame_ = false;
};

#endif
