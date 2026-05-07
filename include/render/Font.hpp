#ifndef FONT_HPP
#define FONT_HPP

#include <SDL2/SDL_ttf.h>
#include <memory>
#include <string>

/// @brief Functor deleter pour TTF_Font (unique_ptr custom delete, appelle TTF_CloseFont)
struct SDLFontDeleter {
    void operator()(TTF_Font* f) const;
};

using SDLFontPtr = std::unique_ptr<TTF_Font, SDLFontDeleter>;

/// @brief Wrapper RAII autour de TTF_Font
class Font {
public:
    /// @brief Charge une police TTF a la taille demandee
    /// @param path Chemin vers le fichier .ttf
    /// @param point_size Taille de la police en points
    /// @throws std::runtime_error si TTF_OpenFont echoue
    Font(const std::string& path, int point_size);

    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    TTF_Font* get() const;
    int point_size() const;

private:
    SDLFontPtr font_;
    int point_size_;
};

#endif
