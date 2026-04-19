#include "InputHandler.hpp"

void InputHandler::poll() {
    // vider les touches de la frame precedente
    pressed_this_frame_.clear();

    SDL_Event event;
    while(SDL_PollEvent(&event)){
        switch(event.type) {
            case SDL_QUIT:
                quit_ = true;
                break;
            case SDL_KEYDOWN:
                // ignorer l'auto-repeat OS pour n'avoir qu'un bord montant
                if (event.key.repeat) break;
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    quit_ = true;
                }
                pressed_this_frame_.insert(event.key.keysym.scancode);
                break;
            default:
                break;
        }
    }
}

bool InputHandler::quit_requested() const {
    return quit_;
}

bool InputHandler::pressed(SDL_Scancode code) const {
    return pressed_this_frame_.count(code) > 0;
}
