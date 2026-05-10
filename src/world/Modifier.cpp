#include "world/Modifier.hpp"
#include "render/Renderer.hpp"
#include "render/draw_helpers.hpp"
#include "world/Tower.hpp"
#include "Unreachable.hpp"
#include <SDL2/SDL.h>

namespace {

SDL_Color color_base_of(ModifierType type) {
    switch (type) {
        case ModifierType::Damage: return {220, 100, 40, 200};
        case ModifierType::Range: return {120, 60, 200, 200};
        case ModifierType::AttackSpeed: return {60, 180, 80, 200};
    }
    unreachable("ModifierType inattendu");
}

} // namespace

Modifier::Modifier(Vec2 position, ModifierType type)
    : position_(position), type_(type) {}

Vec2 Modifier::position() const { return position_; }
ModifierType Modifier::type() const { return type_; }

bool Modifier::affects(const Tower& tower) const {
    return tower.position().distance_squared_to(position_) <= RADIUS * RADIUS;
}

void Modifier::render(Renderer& renderer) const {
    SDL_Rect rect{
        .x = static_cast<int>(position_.x) - SIZE / 2,
        .y = static_cast<int>(position_.y) - SIZE / 2,
        .w = SIZE, .h = SIZE
    };
    const SDL_Color c = color_base_of(type_);
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(renderer.get(), &rect);
    SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer.get(), &rect);
}

std::unique_ptr<Modifier> Modifier::create(ModifierType type, Vec2 position) {
    switch (type) {
        case ModifierType::Damage: return std::make_unique<DamageBoost>(position);
        case ModifierType::Range: return std::make_unique<RangeBoost>(position);
        case ModifierType::AttackSpeed: return std::make_unique<AttackSpeedBoost>(position);
    }
    unreachable("ModifierType inattendu");
}

int Modifier::cost_of(ModifierType type) {
    switch (type) {
        case ModifierType::Damage: return 60;
        case ModifierType::Range: return 50;
        case ModifierType::AttackSpeed: return 70;
    }
    unreachable("ModifierType inattendu");
}

DamageBoost::DamageBoost(Vec2 position) : Modifier(position, ModifierType::Damage) {}
RangeBoost::RangeBoost(Vec2 position) : Modifier(position, ModifierType::Range) {}
AttackSpeedBoost::AttackSpeedBoost(Vec2 pos) : Modifier(pos, ModifierType::AttackSpeed) {}

void DamageBoost::apply(float& damage_mult, float& /*range_mult*/,
                        float& /*attack_speed_mult*/) const {
    damage_mult *= 1.25f;
}

void RangeBoost::apply(float& /*damage_mult*/, float& range_mult,
                       float& /*attack_speed_mult*/) const {
    range_mult *= 1.20f;
}

void AttackSpeedBoost::apply(float& /*damage_mult*/, float& /*range_mult*/,
                             float& attack_speed_mult) const {
    attack_speed_mult *= 1.20f;
}

void Modifier::draw_radius_circle(Renderer& renderer, Vec2 center, ModifierType type) {
    SDL_Color c = color_base_of(type);
    c.a = 180;
    draw::circle(renderer, center, RADIUS, c);
}

void Modifier::draw_ghost(Renderer& renderer, Vec2 center, ModifierType type) {
    SDL_Rect rect{
        .x = static_cast<int>(center.x) - SIZE / 2,
        .y = static_cast<int>(center.y) - SIZE / 2,
        .w = SIZE, .h = SIZE
    };
    const SDL_Color c = color_base_of(type);
    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), c.r, c.g, c.b, 110);
    SDL_RenderFillRect(renderer.get(), &rect);
    SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 160);
    SDL_RenderDrawRect(renderer.get(), &rect);
}
