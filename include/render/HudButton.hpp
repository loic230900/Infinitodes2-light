#ifndef HUD_BUTTON_HPP
#define HUD_BUTTON_HPP

#include "Vec2.hpp"

#include <SDL2/SDL.h>
#include <functional>
#include <string>

class Renderer;
class Font;
class Texture;

/// @brief Bouton rectangulaire de la HUD : libelle, callback, icone
///        optionnelle a gauche.
class HudButton {
public:
    HudButton() = default;
    HudButton(SDL_Rect rect, std::string label, std::function<void()> callback);

    /// @brief True si point est dans le rect du bouton.
    bool contains(Vec2 point) const;

    /// @brief Declenche la callback si elle est attachee.
    void trigger() const;

    /// @brief Rendu du bouton avec etat hovered/enabled.
    void render(Renderer& renderer, const Font& font,
                bool hovered, bool enabled) const;

    /// @brief Expose le rect fige a la construction pour positionner du
    ///        contenu relatif au bouton sans dupliquer le layout.
    SDL_Rect rect() const { return rect_; }

    /// @brief Attache une icone affichee a gauche du libelle.
    ///        Non-proprietaire ; duree de vie garantie par l'appelant
    ///        (cache sprite de Game). nullptr = pas d'icone.
    void set_icon(const Texture* icon) { icon_ = icon; }

private:
    SDL_Rect              rect_     = {0, 0, 0, 0};
    std::string           label_;
    std::function<void()> callback_;
    const Texture*        icon_     = nullptr;  ///< nullable, non-proprietaire
};

#endif
