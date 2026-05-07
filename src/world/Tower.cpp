#include "world/Tower.hpp"
#include "world/Modifier.hpp"
#include "world/Projectile.hpp"
#include "render/Renderer.hpp"
#include "render/Texture.hpp"
#include "render/Font.hpp"
#include "render/SDLDeleters.hpp"
#include "Unreachable.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>

namespace {
    constexpr float PI = 3.14159265358979323846f;

    /// @brief Comparateur de priorite de ciblage pour une tour positionnee
    ///        en `from`. Retourne true ssi `a` est strictement plus prioritaire
    ///        que `b` (strict weak ordering). Critere principal : ennemi le
    ///        plus avance sur le path. Tie-break : distance carree minimale.
    ///        Foncteur partage par Tower::update (std::min_element) et
    ///        Antiair::update (std::partial_sort).
    struct TargetPriority {
        Vec2 from;

        bool operator()(const Enemy* a, const Enemy* b) const {
            if (a->progress() != b->progress()) {
                return a->progress() > b->progress();
            }
            return from.distance_squared_to(a->position())
                 < from.distance_squared_to(b->position());
        }
    };
}

Tower::Tower(TowerType type, Vec2 position, float range, float damage, float attack_speed,
             float rotation_speed, float projectile_speed, int cost)
    : type_(type),
      position_(position),
      range_(range),
      damage_(damage),
      attack_speed_(attack_speed),
      rotation_speed_(rotation_speed),
      projectile_speed_(projectile_speed),
      cost_(cost) {}

void Tower::update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                   std::vector<std::unique_ptr<Projectile>>& projectiles) {
    if (attack_cooldown_ > 0.0f) {
        attack_cooldown_ -= delta;
    }

    const float eff_range = range_ * mod_range_mult_;
    const float range_sq  = eff_range * eff_range;

    std::vector<Enemy*> viable;
    viable.reserve(enemies.size());
    for (const auto& e : enemies) {
        if (!e->is_alive() || e->has_reached_exit()) continue;
        if (!can_target(*e)) continue;
        if (position_.distance_squared_to(e->position()) > range_sq) continue;
        viable.push_back(e.get());
    }
    if (viable.empty()) return;

    Enemy* target = *std::min_element(viable.begin(), viable.end(),
                                      TargetPriority{position_});

    const Vec2  to_target    = target->position() - position_;
    const float target_angle = to_target.angle();

    float diff = target_angle - current_angle_;
    while (diff >  PI) diff -= 2.0f * PI;
    while (diff < -PI) diff += 2.0f * PI;

    const float max_step = rotation_speed_ * delta;
    const bool  aligned  = std::abs(diff) <= max_step;
    if (aligned) {
        current_angle_ = target_angle;
    } else {
        current_angle_ += (diff > 0.0f ? max_step : -max_step);
    }

    const float eff_attack_speed = attack_speed_ * mod_attack_speed_mult_;
    if (aligned && attack_cooldown_ <= 0.0f) {
        projectiles.push_back(emit_projectile(target));
        attack_cooldown_ = 1.0f / eff_attack_speed;
    }
}

bool Tower::can_target(const Enemy& enemy) const {
    return !enemy.is_flying();
}

void Tower::render(Renderer& renderer) const {
    const int size = 40;
    SDL_Rect rect = {
        static_cast<int>(position_.x) - size / 2,
        static_cast<int>(position_.y) - size / 2,
        size, size
    };

    if (sprite_) {
        const double angle_deg = static_cast<double>(current_angle_) * 180.0 / PI;
        SDL_RenderCopyEx(renderer.get(), sprite_->get(),
                         nullptr, &rect,
                         angle_deg, nullptr, SDL_FLIP_NONE);
    } else {
        switch (type_) {
            case TowerType::Basic:
                SDL_SetRenderDrawColor(renderer.get(), 80, 180, 80, 255);
                break;
            case TowerType::Sniper:
                SDL_SetRenderDrawColor(renderer.get(), 180, 180, 80, 255);
                break;
            case TowerType::Cannon:
                SDL_SetRenderDrawColor(renderer.get(), 180, 80, 80, 255);
                break;
            case TowerType::Freezing:
                SDL_SetRenderDrawColor(renderer.get(), 80, 180, 220, 255);
                break;
            case TowerType::Antiair:
                SDL_SetRenderDrawColor(renderer.get(), 140, 80, 200, 255);
                break;
        }
        SDL_RenderFillRect(renderer.get(), &rect);

        SDL_SetRenderDrawColor(renderer.get(), 20, 20, 20, 255);
        const int cx = static_cast<int>(position_.x);
        const int cy = static_cast<int>(position_.y);
        const int tx = cx + static_cast<int>(std::cos(current_angle_) * (size / 2));
        const int ty = cy + static_cast<int>(std::sin(current_angle_) * (size / 2));
        SDL_RenderDrawLine(renderer.get(), cx, cy, tx, ty);
    }

        if (upgrade_level_ > 0 && font_) {
        if (label_cached_level_ != upgrade_level_) {
            const std::string label = "Niv ." + std::to_string(upgrade_level_);
            SDL_Color white{255, 255, 255, 255};
            SDLSurfacePtr surf(TTF_RenderUTF8_Solid(font_->get(), label.c_str(), white));
            if (surf) {
                label_texture_.reset(SDL_CreateTextureFromSurface(renderer.get(), surf.get()));
                if (label_texture_) {
                    label_cached_w_     = surf->w;
                    label_cached_h_     = surf->h;
                    label_cached_level_ = upgrade_level_;
                }
            }
        }
        if (label_texture_) {
            SDL_Rect dst = {
                rect.x + size - label_cached_w_ - 2,
                rect.y - label_cached_h_ - 1,
                label_cached_w_, label_cached_h_
            };
            SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 180);
            SDL_RenderFillRect(renderer.get(), &dst);
            SDL_RenderCopy(renderer.get(), label_texture_.get(), nullptr, &dst);
        }
    }
}

Vec2 Tower::position() const { return position_; }
TowerType Tower::type() const { return type_; }
float Tower::range() const { return range_; }
float Tower::damage() const { return damage_; }
int Tower::cost() const { return cost_; }

std::unique_ptr<Tower> Tower::create(TowerType type, Vec2 position) {
    switch (type) {
        case TowerType::Basic: return std::make_unique<Basic>(position);
        case TowerType::Sniper: return std::make_unique<Sniper>(position);
        case TowerType::Cannon: return std::make_unique<Cannon>(position);
        case TowerType::Freezing: return std::make_unique<Freezing>(position);
        case TowerType::Antiair: return std::make_unique<Antiair>(position);
    }
    unreachable("TowerType inattendu");
}

int Tower::cost_of(TowerType type) {
    switch (type) {
        case TowerType::Basic: return 50;
        case TowerType::Sniper: return 100;
        case TowerType::Cannon: return 120;
        case TowerType::Freezing: return 80;
        case TowerType::Antiair: return 90;
    }
    unreachable("TowerType inattendu");
}

std::unique_ptr<Projectile> Tower::emit_projectile(Enemy* target) {
    const float eff_damage = damage_ * mod_damage_mult_;
    return std::make_unique<Projectile>(position_, target, projectile_speed_, eff_damage, this);
}

bool Tower::can_upgrade() const { return upgrade_level_ < MAX_UPGRADE_LEVEL; }
int  Tower::upgrade_level() const { return upgrade_level_; }

int Tower::upgrade_cost() const {
    if (!can_upgrade()) return 0;
    return cost_ * (upgrade_level_ + 1) / 2;
}

void Tower::upgrade() {
    if (!can_upgrade()) return;
    damage_       *= UPGRADE_DAMAGE_MULT;
    range_        *= UPGRADE_RANGE_MULT;
    attack_speed_ *= UPGRADE_ATTACK_SPEED_MULT;
    ++upgrade_level_;
}

void Tower::set_sprite(std::shared_ptr<Texture> sprite) { sprite_ = std::move(sprite); }
void Tower::set_font(std::shared_ptr<Font> font) { font_ = std::move(font); }

void Tower::draw_range_circle(Renderer& renderer) const {
    constexpr int   SEGMENTS = 48;
    constexpr float TAU      = 2.0f * PI;
    const float     radius   = effective_stats().range;

    SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer.get(), 255, 255, 255, 180);

    std::array<SDL_Point, SEGMENTS + 1> pts;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const float a = (TAU * static_cast<float>(i)) / SEGMENTS;
        pts[i].x = static_cast<int>(position_.x + radius * std::cos(a));
        pts[i].y = static_cast<int>(position_.y + radius * std::sin(a));
    }
    SDL_RenderDrawLines(renderer.get(), pts.data(), static_cast<int>(pts.size()));
}

TowerStats Tower::stats() const {
    return {damage_, range_, attack_speed_, projectile_speed_};
}

TowerStats Tower::next_level_stats() const {
    if (!can_upgrade()) return stats();
    return {
        damage_       * UPGRADE_DAMAGE_MULT,
        range_        * UPGRADE_RANGE_MULT,
        attack_speed_ * UPGRADE_ATTACK_SPEED_MULT,
        projectile_speed_
    };
}

TowerStats Tower::base_stats_of(TowerType type) {
    return create(type, {0.0f, 0.0f})->stats();
}

int Tower::xp() const { return xp_; }

int Tower::current_tier() const {
    int tier = 0;
    for (const int threshold : XP_TIER_THRESHOLDS) {
        if (xp_ >= threshold) ++tier;
    }
    return tier;
}

int Tower::xp_to_next_tier() const {
    const int t = current_tier();
    if (t >= MAX_TIER) return 0;
    return XP_TIER_THRESHOLDS[t] - xp_;
}

void Tower::grant_xp(int amount) {
    if (amount <= 0) return;
    const int prev_tier = current_tier();
    xp_ += amount;
    const int new_tier = current_tier();
    for (int t = prev_tier + 1; t <= new_tier; ++t) {
        apply_tier_bonus(t);
    }
}

void Tower::apply_tier_bonus(int /*tier*/) {
    // boost generique: leger renforcement de stats a chaque palier
    damage_ *= 1.10f;
    range_  *= 1.05f;
}

Basic::Basic(Vec2 position)
    : Tower(TowerType::Basic, position, 150.0f, 15.0f, 1.0f, 4.0f, 300.0f, 50) {}

Sniper::Sniper(Vec2 position)
    : Tower(TowerType::Sniper, position, 400.0f, 60.0f, 0.4f, 2.0f, 600.0f, 100) {}

Cannon::Cannon(Vec2 position)
    : Tower(TowerType::Cannon, position, 130.0f, 40.0f, 0.6f, 2.5f, 200.0f, 120) {}

Freezing::Freezing(Vec2 position)
    : Tower(TowerType::Freezing, position, 140.0f, 5.0f, 1.2f, 4.0f, 250.0f, 80) {}

Antiair::Antiair(Vec2 position)
    : Tower(TowerType::Antiair, position, 200.0f, 25.0f, 1.0f, 5.0f, 500.0f, 90) {}

bool Freezing::can_target(const Enemy&) const {
    return true;
}

bool Antiair::can_target(const Enemy& enemy) const {
    return enemy.is_flying();
}

std::unique_ptr<Projectile> Sniper::emit_projectile(Enemy* target) {
    const float eff_damage = damage_ * mod_damage_mult_;
    if (penetration_ > 0) {
        return std::make_unique<PenetrationProjectile>(
            position_, target, projectile_speed_, eff_damage, penetration_, this);
    }
    return std::make_unique<Projectile>(
        position_, target, projectile_speed_, eff_damage, this);
}

std::unique_ptr<Projectile> Cannon::emit_projectile(Enemy* target) {
    const float eff_damage = damage_ * mod_damage_mult_;
    if (aoe_radius_ > 0.0f) {
        return std::make_unique<AoeProjectile>(
            position_, target, projectile_speed_, eff_damage, aoe_radius_, this);
    }
    return std::make_unique<Projectile>(
        position_, target, projectile_speed_, eff_damage, this);
}

std::unique_ptr<Projectile> Freezing::emit_projectile(Enemy* target) {
    const float eff_damage = damage_ * mod_damage_mult_;
    return std::make_unique<SlowProjectile>(
        position_, target, projectile_speed_, eff_damage,
        slow_factor_, slow_duration_, this);
}

void Basic::apply_tier_bonus(int tier) {
    Tower::apply_tier_bonus(tier);
    // pas de specialisation : Basic mise sur les boosts generiques
}

void Sniper::apply_tier_bonus(int tier) {
    Tower::apply_tier_bonus(tier);
    ++penetration_;   // tier 1 -> traverse 1, tier 2 -> 2, tier 3 -> 3
}

void Cannon::apply_tier_bonus(int tier) {
    Tower::apply_tier_bonus(tier);
    // progression additive du rayon : 0 -> 30 -> 50 -> 70 px
    aoe_radius_ += 20.0f + 10.0f * static_cast<float>(tier - 1);
}

void Freezing::apply_tier_bonus(int tier) {
    Tower::apply_tier_bonus(tier);
    slow_factor_ *= 0.85f;   // 0.50 -> 0.42 -> 0.36 -> 0.31
}

void Tower::refresh_modifiers(const std::vector<std::unique_ptr<Modifier>>& modifiers) {
    mod_damage_mult_       = 1.0f;
    mod_range_mult_        = 1.0f;
    mod_attack_speed_mult_ = 1.0f;
    for (const auto& m : modifiers) {
        if (m && m->affects(*this)) {
            m->apply(mod_damage_mult_, mod_range_mult_, mod_attack_speed_mult_);
        }
    }
}

TowerStats Tower::effective_stats() const {
    return {
        damage_       * mod_damage_mult_,
        range_        * mod_range_mult_,
        attack_speed_ * mod_attack_speed_mult_,
        projectile_speed_
    };
}

TowerStats Tower::next_level_effective_stats() const {
    if (!can_upgrade()) return effective_stats();
    return {
        damage_       * UPGRADE_DAMAGE_MULT       * mod_damage_mult_,
        range_        * UPGRADE_RANGE_MULT        * mod_range_mult_,
        attack_speed_ * UPGRADE_ATTACK_SPEED_MULT * mod_attack_speed_mult_,
        projectile_speed_
    };
}

void Antiair::apply_tier_bonus(int tier) {
    Tower::apply_tier_bonus(tier);
    ++max_targets_;   // tier 1 -> 2 cibles, tier 2 -> 3, tier 3 -> 4
}

void Antiair::update(float delta,
                     const std::vector<std::unique_ptr<Enemy>>& enemies,
                     std::vector<std::unique_ptr<Projectile>>& projectiles) {
    if (attack_cooldown_ > 0.0f) {
        attack_cooldown_ -= delta;
    }

    const float eff_range = range_ * mod_range_mult_;
    const float range_sq  = eff_range * eff_range;

    std::vector<Enemy*> viable;
    viable.reserve(enemies.size());
    for (const auto& e : enemies) {
        if (!e->is_alive() || e->has_reached_exit()) continue;
        if (!can_target(*e)) continue;
        if (position_.distance_squared_to(e->position()) > range_sq) continue;
        viable.push_back(e.get());
    }
    if (viable.empty()) return;

    // Garde les max_targets_ plus prioritaires en tete via partial_sort
    // (les plus avances sur le path, tie-break par distance).
    const std::size_t max_n = static_cast<std::size_t>(max_targets_);
    const std::size_t k     = std::min(max_n, viable.size());
    std::partial_sort(viable.begin(), viable.begin() + k, viable.end(),
                      TargetPriority{position_});
    viable.resize(k);

    Enemy*      primary      = viable.front();
    const Vec2  to_primary   = primary->position() - position_;
    const float target_angle = to_primary.angle();

    float diff = target_angle - current_angle_;
    while (diff >  PI) diff -= 2.0f * PI;
    while (diff < -PI) diff += 2.0f * PI;

    const float max_step = rotation_speed_ * delta;
    const bool  aligned  = std::abs(diff) <= max_step;
    if (aligned) {
        current_angle_ = target_angle;
    } else {
        current_angle_ += (diff > 0.0f ? max_step : -max_step);
    }

    // tir : un projectile par cible, cooldown unique pour le cycle entier
    const float eff_attack_speed = attack_speed_ * mod_attack_speed_mult_;
    if (aligned && attack_cooldown_ <= 0.0f) {
        for (Enemy* t : viable) {
            projectiles.push_back(emit_projectile(t));
        }
        attack_cooldown_ = 1.0f / eff_attack_speed;
    }
}
