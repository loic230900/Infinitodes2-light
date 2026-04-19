#ifndef INPUTHANDLER_HPP
#define INPUTHANDLER_HPP

#include <SDL2/SDL.h>
#include <unordered_set>

/// @brief Centralise le polling des evenements SDL et expose
///        les touches pressees pendant la frame courante
class InputHandler {
public:
    InputHandler() = default;

    /// @brief Poll tous les evenements accumules depuis le dernier appel
    ///        et reinitialise la liste des touches pressees
    void poll();

    /// @brief Vrai si l'utilisateur veut quitter (croix, Echap)
    bool quit_requested() const;

    /// @brief Vrai si la touche vient d'etre pressee pendant cette frame
    /// @param code Scancode SDL 
    bool pressed(SDL_Scancode code) const;

private:
    bool quit_ = false;
    std::unordered_set<SDL_Scancode> pressed_this_frame_;
};

#endif
