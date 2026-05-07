#ifndef HUD_END_OVERLAY_HPP
#define HUD_END_OVERLAY_HPP

#include "render/HudButton.hpp"
#include "render/HudActions.hpp"
#include "Vec2.hpp"

class Renderer;
class Font;
class Partie;

/// @brief Overlay sombre + titre Victoire/Defaite + boutons rejouer /
///        niveau suivant. Affiche par EndScene apres render() de la HUD.
class HudEndOverlay {
public:
    HudEndOverlay(const Font& font, const Font& title_font);

    HudEndOverlay(const HudEndOverlay&) = delete;
    HudEndOverlay& operator=(const HudEndOverlay&) = delete;

    /// @brief Re-appelable (recalcule les rects).
    void bind(const Partie& partie, HudActions actions,
              int win_w, int win_h);

    void render(Renderer& renderer, Vec2 mouse, int win_w, int win_h) const;

    /// @brief Mode fin de partie (modal).
    void handle_click(Vec2 mouse);

private:
    const Font& font_;
    const Font& title_font_;
    const Partie* partie_ = nullptr;

    HudActions actions_;
    HudButton restart_button_;
    HudButton next_level_button_;
};

#endif
