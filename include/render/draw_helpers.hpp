#ifndef DRAW_HELPERS_HPP
#define DRAW_HELPERS_HPP

#include "render/Renderer.hpp"
#include "Vec2.hpp"
#include <SDL2/SDL.h>
#include <cmath>
#include <vector>

namespace draw {

/// @brief Trace un cercle (polyline ferme) centre sur center, en `segments`
///        segments. Active SDL_BLENDMODE_BLEND avant le trace pour respecter
///        l'alpha de `color`.
inline void circle(Renderer& renderer, Vec2 center, float radius, SDL_Color color,
                   int segments = 48) {
    constexpr float TAU = 2.0f * 3.14159265359f;

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a);

    std::vector<SDL_Point> pts(static_cast<std::size_t>(segments) + 1);
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const float a = (TAU * static_cast<float>(i)) / static_cast<float>(segments);
        pts[i].x = static_cast<int>(center.x + radius * std::cos(a));
        pts[i].y = static_cast<int>(center.y + radius * std::sin(a));
    }
    SDL_RenderDrawLines(renderer.get(), pts.data(), static_cast<int>(pts.size()));
}

} // namespace draw

#endif
