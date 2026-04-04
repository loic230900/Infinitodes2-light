#include "InputHandler.hpp"

void InputHandler::poll() {
    SDL_Event event;
    while(SDL_PollEvent(&event)){
        switch(event.type) {
            case SDL_QUIT:
                quit_ = true;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    quit_ = true;
                }
                break;
            default:
                break;
        }
    }
}

bool InputHandler::quit_requested() const {
        return quit_;
}