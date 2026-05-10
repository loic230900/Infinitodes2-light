#ifndef HUD_BUTTON_HPP
#define HUD_BUTTON_HPP

#include "Vec2.hpp"

#include <SDL2/SDL.h>
#include <functional>
#include <string>

class Renderer;
class Font;
class Texture;

/// @brief Bouton rectangulaire : libelle, callback, icone optionnelle.
class HudButton {
public:
    HudButton() = default;
    HudButton(SDL_Rect rect, std::string label, std::function<void()> callback);

    bool contains(Vec2 point) const;

    void trigger() const;

    void render(Renderer& renderer, const Font& font,
                bool hovered, bool enabled) const;

    SDL_Rect rect() const { return rect_; }

    /// @brief icone non-proprietaire ; duree de vie garantie par l'appelant.
    void set_icon(const Texture* icon) { icon_ = icon; }

private:
    SDL_Rect rect_{.x = 0, .y = 0, .w = 0, .h = 0};
    std::string label_;
    std::function<void()> callback_;
    const Texture* icon_ = nullptr;  ///< nullable, non-proprietaire
};

#endif
