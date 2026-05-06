#include "doctest.h"
#include "input/InputHandler.hpp"
#include <SDL2/SDL.h>

namespace {

// init SDL_INIT_EVENTS une fois pour permettre SDL_PollEvent dans poll().
// Pattern calque sur TTFGuard de test_font.cpp.
struct SDLGuard {
    SDLGuard()  { SDL_Init(SDL_INIT_EVENTS); }
    ~SDLGuard() { SDL_Quit(); }
};
static SDLGuard sdl_guard;

} // namespace

TEST_CASE("InputHandler : etat par defaut") {
    InputHandler input;
    CHECK_FALSE(input.quit_requested());
    CHECK_FALSE(input.pressed(SDL_SCANCODE_SPACE));
    CHECK_FALSE(input.mouse_clicked());
    CHECK_FALSE(input.mouse_right_clicked());
    CHECK(input.mouse_position().x == doctest::Approx(0.0f));
    CHECK(input.mouse_position().y == doctest::Approx(0.0f));
}

TEST_CASE("InputHandler : poll() sans evenement laisse les flags a faux") {
    InputHandler input;
    // vide la queue d'evenements : aucune interaction pendant le test
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    input.poll();
    CHECK_FALSE(input.mouse_clicked());
    CHECK_FALSE(input.mouse_right_clicked());
    CHECK_FALSE(input.pressed(SDL_SCANCODE_SPACE));
}

TEST_CASE("InputHandler : injection d'un SDL_MOUSEBUTTONDOWN gauche") {
    InputHandler input;
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

    SDL_Event ev{};
    ev.type = SDL_MOUSEBUTTONDOWN;
    ev.button.button = SDL_BUTTON_LEFT;
    ev.button.x = 123;
    ev.button.y = 45;
    SDL_PushEvent(&ev);

    input.poll();
    CHECK(input.mouse_clicked());
    CHECK(input.mouse_position().x == doctest::Approx(123.0f));
    CHECK(input.mouse_position().y == doctest::Approx(45.0f));

    // le flag doit etre reset a la frame suivante
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    input.poll();
    CHECK_FALSE(input.mouse_clicked());
    // la position, elle, doit etre conservee
    CHECK(input.mouse_position().x == doctest::Approx(123.0f));
}

TEST_CASE("InputHandler : injection d'un SDL_MOUSEBUTTONDOWN droit") {
    InputHandler input;
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

    SDL_Event ev{};
    ev.type = SDL_MOUSEBUTTONDOWN;
    ev.button.button = SDL_BUTTON_RIGHT;
    ev.button.x = 10;
    ev.button.y = 20;
    SDL_PushEvent(&ev);

    input.poll();
    CHECK(input.mouse_right_clicked());
    CHECK_FALSE(input.mouse_clicked());
}
