#include "render/Font.hpp"
#include <stdexcept>

void SDLFontDeleter::operator()(TTF_Font* f) const {
    if (f) TTF_CloseFont(f);
}

Font::Font(const std::string& path, int point_size)
    : font_(TTF_OpenFont(path.c_str(), point_size)),
      point_size_(point_size) {
    if (!font_) {
        throw std::runtime_error(std::string("TTF_OpenFont: ") + TTF_GetError());
    }
}

TTF_Font* Font::get() const { return font_.get(); }
int Font::point_size() const { return point_size_; }
