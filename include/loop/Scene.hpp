#ifndef SCENE_HPP
#define SCENE_HPP

#include "Vec2.hpp"

class InputHandler;
class Renderer;

/// @brief Interface des scenes du jeu (Playing, End, Editor). Game garde
///        la scene courante en unique_ptr et appelle les 3 methodes a
///        chaque frame.
class Scene {
public:
    virtual ~Scene() = default;

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    virtual void handle_input(const InputHandler& input) = 0;
    virtual void update(float delta) = 0;
    virtual void render(Renderer& renderer, Vec2 mouse_pos) const = 0;

protected:
    Scene() = default;
};

#endif
