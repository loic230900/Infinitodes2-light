#include "world/Projectile.hpp"
#include "world/Enemy.hpp"
#include "world/Tower.hpp"
#include "render/Renderer.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

// constructeur de base

Projectile::Projectile(Vec2 position, Enemy* target, float speed, float damage,
                       Tower* origin)
    : position_(position)
    , target_(target)
    , origin_(origin)
    , speed_(speed)
    , damage_(damage)
{}

// mise a jour: re-validation de la cible, homing, collision

void Projectile::update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!alive_) return;

    const bool target_valid = std::any_of(enemies.begin(), enemies.end(),
        [this](const std::unique_ptr<Enemy>& e) {
            return e.get() == target_
                && e->is_alive()
                && !e->has_reached_exit();
        });

    if (!target_valid) {
        alive_ = false;
        return;
    }

    const Vec2 target_pos = target_->position();
    const Vec2 to_target  = target_pos - position_;
    const float dist      = to_target.length();

    if (dist <= HIT_RADIUS) {
        apply_impact(*target_, enemies);
        alive_ = false;
        return;
    }

    const float step = speed_ * delta;
    if (step >= dist) {
        position_ = target_pos;
        apply_impact(*target_, enemies);
        alive_ = false;
    } else {
        position_ += to_target.normalized() * step;
    }
}

// effet par defaut: degats + credit XP si kill

void Projectile::apply_impact(Enemy& target,
                              const std::vector<std::unique_ptr<Enemy>>& /*enemies*/) {
    const bool was_alive = target.is_alive();
    target.take_damage(damage_);
    if (was_alive && !target.is_alive() && origin_ != nullptr) {
        origin_->grant_xp(1);
    }
}

// accesseurs
bool Projectile::is_alive()  const { return alive_;    }
Vec2 Projectile::position()  const { return position_; }

// rendu: petit carre jaune
void Projectile::render(Renderer& renderer) const {
    if (!alive_) return;
    const int size = 6;
    SDL_Rect rect = {
        static_cast<int>(position_.x) - size / 2,
        static_cast<int>(position_.y) - size / 2,
        size, size
    };
    SDL_SetRenderDrawColor(renderer.get(), 240, 240, 100, 255);
    SDL_RenderFillRect(renderer.get(), &rect);
}

// SlowProjectile

SlowProjectile::SlowProjectile(Vec2 position, Enemy* target, float speed, float damage,
                               float slow_factor, float slow_duration,
                               Tower* origin)
    : Projectile(position, target, speed, damage, origin)
    , slow_factor_(slow_factor)
    , slow_duration_(slow_duration)
{}

void SlowProjectile::apply_impact(Enemy& target,
                                  const std::vector<std::unique_ptr<Enemy>>& enemies) {
    Projectile::apply_impact(target, enemies);   // degats + credit XP centralises
    target.apply_slow(slow_factor_, slow_duration_);
}

// AoeProjectile

AoeProjectile::AoeProjectile(Vec2 position, Enemy* target, float speed, float damage,
                             float aoe_radius, Tower* origin)
    : Projectile(position, target, speed, damage, origin)
    , aoe_radius_(aoe_radius)
{}

void AoeProjectile::apply_impact(Enemy& target,
                                 const std::vector<std::unique_ptr<Enemy>>& enemies) {
    // damage + XP sur la cible primaire
    Projectile::apply_impact(target, enemies);

    // splash sur les voisins dans le rayon — XP aussi sur les kills splash
    // (sinon AOE serait penalisee vs damage direct pour le gain d'XP)
    const Vec2  epicenter = target.position();
    const float r_sq      = aoe_radius_ * aoe_radius_;
    for (const auto& e : enemies) {
        Enemy* other = e.get();
        if (other == &target) continue;
        if (!other->is_alive() || other->has_reached_exit()) continue;
        if (epicenter.distance_squared_to(other->position()) > r_sq) continue;

        const bool was_alive = other->is_alive();
        other->take_damage(damage_);
        if (was_alive && !other->is_alive() && origin_ != nullptr) {
            origin_->grant_xp(1);
        }
    }
}

// PenetrationProjectile

PenetrationProjectile::PenetrationProjectile(Vec2 position, Enemy* target,
                                             float speed, float damage,
                                             int max_penetration, Tower* origin)
    : Projectile(position, target, speed, damage, origin)
    , max_penetration_(max_penetration)
{
    already_hit_.reserve(static_cast<std::size_t>(max_penetration + 1));
}

Enemy* PenetrationProjectile::find_next_target(
    const std::vector<std::unique_ptr<Enemy>>& enemies) const {
    Enemy* best      = nullptr;
    float  best_d_sq = std::numeric_limits<float>::max();

    for (const auto& e : enemies) {
        Enemy* candidate = e.get();
        if (!candidate->is_alive() || candidate->has_reached_exit()) continue;

        // exclure les deja touches (comparaison de pointeurs bruts, pas de deref)
        if (std::find(already_hit_.begin(), already_hit_.end(), candidate)
                != already_hit_.end()) continue;

        // filtre cone avant : ne pas faire demi-tour vers un ennemi depasse
        const Vec2  to_other = candidate->position() - position_;
        if (to_other.normalized().dot(last_direction_) <= 0.0f) continue;

        const float d_sq = to_other.length_squared();
        if (d_sq < best_d_sq) {
            best_d_sq = d_sq;
            best      = candidate;
        }
    }
    return best;
}

void PenetrationProjectile::update(float delta,
                                   const std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!alive_) return;

    // re-valider la cible courante
    const bool target_valid = (target_ != nullptr) && std::any_of(
        enemies.begin(), enemies.end(),
        [this](const std::unique_ptr<Enemy>& e) {
            return e.get() == target_ && e->is_alive() && !e->has_reached_exit();
        });

    if (!target_valid) {
        target_ = find_next_target(enemies);
        if (target_ == nullptr) { alive_ = false; return; }
    }

    const Vec2  target_pos = target_->position();
    const Vec2  to_target  = target_pos - position_;
    const float dist       = to_target.length();

    if (dist > 1e-6f) last_direction_ = to_target.normalized();

    auto handle_impact = [&]() {
        apply_impact(*target_, enemies);
        already_hit_.push_back(target_);
        ++impacts_done_;
        if (impacts_done_ > max_penetration_) { alive_ = false; return; }
        target_ = find_next_target(enemies);
        if (target_ == nullptr) alive_ = false;
    };

    if (dist <= HIT_RADIUS) {
        handle_impact();
        return;
    }

    const float step = speed_ * delta;
    if (step >= dist) {
        position_ = target_pos;
        handle_impact();
    } else {
        position_ += last_direction_ * step;
    }
}
