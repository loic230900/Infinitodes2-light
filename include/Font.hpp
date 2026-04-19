#ifndef FONT_HPP
#define FONT_HPP

#include <SDL2/SDL_ttf.h>
#include <memory>
#include <string>

/// @brief Functor deleter pour TTF_Font (unique_ptr custom delete, appelle TTF_CloseFont)
struct SDLFontDeleter {
    void operator()(TTF_Font* f) const;
};

/// @brief Alias pour smart_ptr
using SDLFontPtr = std::unique_ptr<TTF_Font, SDLFontDeleter>;

/// @brief Wrapper autour de TTF_Font
class Font {
public:
    /// @brief Charge une police TTF a la taille demandee
    /// @param path Chemin vers le fichier .ttf
    /// @param point_size Taille de la police en points
    /// @throws std::runtime_error si TTF_OpenFont echoue
    Font(const std::string& path, int point_size);

    // ressource unique : non copiable
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    /// @brief acces au handle brut SDL_ttf pour le rendu
    TTF_Font* get() const;

    /// @brief taille en points de la police chargee
    int point_size() const;

private:
    SDLFontPtr font_;
    int point_size_;
};

#endif
