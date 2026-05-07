#ifndef HUD_BOTTOM_BAR_HPP
#define HUD_BOTTOM_BAR_HPP

class Renderer;
class Font;

/// @brief Barre inferieure de la HUD : legende clavier (statique, ne
///        depend ni de la Partie ni d'aucune entree dynamique).
class HudBottomBar {
public:
    explicit HudBottomBar(const Font& small_font);

    HudBottomBar(const HudBottomBar&) = delete;
    HudBottomBar& operator=(const HudBottomBar&) = delete;

    void render(Renderer& renderer, int win_w, int win_h) const;

private:
    const Font& small_font_;
};

#endif
