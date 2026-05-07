#ifndef INPUTHANDLER_HPP
#define INPUTHANDLER_HPP

#include "Vec2.hpp"
#include <SDL2/SDL.h>
#include <unordered_set>

/// @brief Polling SDL : touches pressees dans la frame, position souris,
///        clics. Bord montant pour les touches et clics, etat instantane
///        pour mouse_left_held (drag).
class InputHandler {
public:
    InputHandler() = default;

    /// @brief Reinitialise les flags de la frame ; la position souris reste
    ///        memorisee entre frames.
    void poll();

    bool quit_requested() const;

    /// @brief Bord montant : vrai si la touche vient d'etre pressee.
    bool pressed(SDL_Scancode code) const;

    Vec2 mouse_position() const;

    /// @brief Bord montant gauche.
    bool mouse_clicked() const;

    /// @brief Bord montant droit.
    bool mouse_right_clicked() const;

    /// @brief Etat instantane (SDL_GetMouseState), pour le drag-paint.
    bool mouse_left_held() const;

private:
    bool quit_ = false;
    std::unordered_set<SDL_Scancode> pressed_this_frame_;

    Vec2 mouse_pos_{};
    bool left_click_this_frame_ = false;
    bool right_click_this_frame_ = false;
};

#endif
