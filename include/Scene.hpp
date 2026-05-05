#ifndef SCENE_HPP
#define SCENE_HPP

#include "Vec2.hpp"

class InputHandler;
class Renderer;

/// @brief Etat polymorphique de la boucle principale.
///        Une scene gere ses entrees, son update et son rendu.
///        Game possede la scene courante via unique_ptr et delegue
///        a chaque frame, sans connaitre les concretes.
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
