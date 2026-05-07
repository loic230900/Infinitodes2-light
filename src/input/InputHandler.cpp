#include "input/InputHandler.hpp"

void InputHandler::poll() {
    // reset des flags "bord montant" : ne persistent qu'une frame
    pressed_this_frame_.clear();
    left_click_this_frame_  = false;
    right_click_this_frame_ = false;
    // mouse_pos_ conserve sa derniere valeur : le curseur ne disparait pa
    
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

            case SDL_MOUSEMOTION:
                mouse_pos_ = Vec2(static_cast<float>(event.motion.x),
                                    static_cast<float>(event.motion.y));
                break;
            
            case SDL_MOUSEBUTTONDOWN:
                // SDL_MOUSEBUTTONDOWN livre aussi les coordonnees: on les capture
                // pour le cas ou l'utilisateur clique sans avoir bouge la souris avant
                mouse_pos_ = Vec2(static_cast<float>(event.button.x),
                                    static_cast<float>(event.button.y));
                if (event.button.button == SDL_BUTTON_LEFT) left_click_this_frame_ = true;
                else if (event.button.button == SDL_BUTTON_RIGHT) right_click_this_frame_ = true;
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

Vec2 InputHandler::mouse_position() const {
    return mouse_pos_;
}

bool InputHandler::mouse_clicked() const {
    return left_click_this_frame_;
}

bool InputHandler::mouse_right_clicked() const {
    return right_click_this_frame_;
}

bool InputHandler::mouse_left_held() const {
    return (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
}