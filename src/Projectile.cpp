#include "Projectile.hpp"
#include "Enemy.hpp"
#include "Renderer.hpp"
#include <SDL2/SDL.h>
#include <algorithm>

// constructeur de base

Projectile::Projectile(Vec2 position, Enemy* target, float speed, float damage)
    : position_(position)
    , target_(target)
    , speed_(speed)
    , damage_(damage)
{}

// mise a jour: re-validation de la cible, homing, collision

void Projectile::update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies) {
    if (!alive_) return;

    // re-valider que la cible est toujours presente, vivante et dans le jeu
    const bool target_valid = std::any_of(enemies.begin(), enemies.end(),
        [this](const std::unique_ptr<Enemy>& e) {
            return e.get() == target_
                && e->is_alive()
                && !e->has_reached_exit();
        });

    if (!target_valid) {
        // cible disparue: le projectile meurt sans impact
        alive_ = false;
        return;
    }

    // target_ est garanti utilisable a partir d'ici
    const Vec2 target_pos = target_->position();
    const Vec2 to_target = target_pos - position_;
    const float dist = to_target.length();

    // deja en contact: impact immediat
    if (dist <= HIT_RADIUS) {
        on_hit(*target_);
        alive_ = false;
        return;
    }

    // avancer
    const float step = speed_ * delta;
    if (step >= dist) {
        // on atteint la cible pendant cette frame
        position_ = target_pos;
        on_hit(*target_);
        alive_ = false;
    } else {
        position_ += to_target.normalized() * step;
    }
}

// effet par defaut: degats simples
void Projectile::on_hit(Enemy& target) {
    target.take_damage(damage_);
}

// accesseurs
bool Projectile::is_alive() const { return alive_; }
Vec2 Projectile::position() const { return position_; }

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

SlowProjectile::SlowProjectile(Vec2 position, Enemy* target,float speed, float damage,
                               float slow_factor, float slow_duration)
    : Projectile(position, target, speed, damage)
    , slow_factor_(slow_factor)
    , slow_duration_(slow_duration)
{}

void SlowProjectile::on_hit(Enemy& target) {
    target.take_damage(damage_);
    target.apply_slow(slow_factor_, slow_duration_);
}
