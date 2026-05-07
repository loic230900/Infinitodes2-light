#ifndef HUD_TOP_BAR_HPP
#define HUD_TOP_BAR_HPP

class Renderer;
class Font;
class Partie;

/// @brief Barre superieure : argent, vies, etat de la vague, countdown ambre.
///        Lecture seule sur Partie + WaveManager.
class HudTopBar {
public:
    explicit HudTopBar(const Font& font);

    HudTopBar(const HudTopBar&) = delete;
    HudTopBar& operator=(const HudTopBar&) = delete;

    void bind(const Partie& partie);

    /// @brief No-op si bind() n'a pas ete appele.
    void render(Renderer& renderer, int win_w) const;

private:
    const Font& font_;
    const Partie* partie_ = nullptr;
};

#endif
