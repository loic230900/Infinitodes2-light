#ifndef INPUTHANDLER_HPP
#define INPUTHANDLER_HPP

#include <SDL2/SDL.h>

/// @brief Centralise le polling des evenemetns
class InputHandler{
public:
    InputHandler() = default;

    /// @brief Poll tous les evenements
    void poll();

    /// @brief Vrai si l'user veut quitter 
    bool quit_requested() const;

private:
    bool quit_ = false;
};

#endif