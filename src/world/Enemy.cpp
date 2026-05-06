#include "world/Enemy.hpp"
#include "render/Renderer.hpp"
#include <SDL2/SDL.h>
#include "render/Texture.hpp"
#include <algorithm>

namespace {
    constexpr float PI = 3.14159265358979323846f;

    constexpr float ARMORED_REGEN_PER_SEC = 3.0f;
    constexpr float HELI_AURA_RADIUS      = 150.0f;
    constexpr float HELI_AURA_HEAL        = 30.0f;
}

// constructeur primaire

Enemy::Enemy(EnemyType type, float max_hp, float speed, float armor, bool flying,
             int reward, const std::vector<Vec2>& path)
    : type_(type)
    , hp_(max_hp)
    , max_hp_(max_hp)
    , speed_(speed)
    , base_speed_(speed)
    , armor_(armor)
    , flying_(flying)
    , reward_(reward)
    , position_(path.front())
    , path_(path)
{
    if (path.size() >= 2) {
        facing_angle_ = (path[1] - path[0]).angle();
    }
}

// ctor de split: delegue au primaire puis repositionne en plein chemin.
// La delegation evite de dupliquer l'initializer list.
Enemy::Enemy(EnemyType type, float max_hp, float speed, float armor, bool flying,
             int reward, const std::vector<Vec2>& path, Vec2 start_pos, int start_waypoint)
    : Enemy(type, max_hp, speed, armor, flying, reward, path)
{
    position_ = start_pos;
    current_waypoint_ = start_waypoint;
    if (static_cast<std::size_t>(start_waypoint) < path.size()) {
        const Vec2 dir = path[start_waypoint] - start_pos;
        if (dir.length_squared() > 1e-6f) {
            facing_angle_ = dir.angle();
        }
    }
}

// deplacement

void Enemy::update(float delta) {
    if(reached_exit_ || !is_alive()) return;

    float effective_speed = speed_ * slow_factor_;

    if (slow_timer_ > 0.0f) {
        slow_timer_ -= delta;
        if (slow_timer_ <= 0.0f) {
            slow_factor_ = 1.0f;
        }
    }
    float remaining = effective_speed * delta;

    while (remaining > 0.0f && current_waypoint_ < static_cast<int>(path_.size())) {
        Vec2 target = path_[current_waypoint_];
        Vec2 direction = target - position_;
        float dist = direction.length();

        if (dist <= remaining) {
            position_ = target;
            remaining -= dist;
            ++current_waypoint_;
        } else {
            position_ += direction.normalized() * remaining;
            remaining = 0.0f;
        }
    }

    if (current_waypoint_ >= static_cast<int>(path_.size())) {
        reached_exit_ = true;
    }

    if (!reached_exit_) {
        const Vec2 direction = path_[current_waypoint_] - position_;
        if (direction.length_squared() > 1e-6f) {
            facing_angle_ = direction.angle();
        }
    }
}

//accesseurs
bool Enemy::is_alive() const { return hp_ > 0.0f; }
bool Enemy::has_reached_exit() const { return reached_exit_; }
Vec2 Enemy::position() const { return position_; }
EnemyType Enemy::type() const { return type_; }
float Enemy::hp() const { return hp_; }
float Enemy::max_hp() const { return max_hp_; }
float Enemy::armor() const { return armor_; }
bool Enemy::is_flying() const { return flying_; }
int Enemy::reward() const { return reward_; }
float Enemy::facing_angle() const { return facing_angle_; }

// accesseurs protected pour les derives (split, forwards vers un spawn)
const std::vector<Vec2>& Enemy::path() const { return path_; }
int Enemy::current_waypoint() const          { return current_waypoint_; }

// interaction combat

void Enemy::take_damage(float amount) {
    float effective_damage = amount * (1.0f - armor_);
    hp_ -= effective_damage;
    if (hp_ < 0.0f) hp_ = 0.0f;
}

// Heal symetrique : plafonne a max_hp_, no-op sur un mort (pas de resurrection).
// Le garde hp_ <= 0 est ce qui distingue heal() d'une simple addition arithmetique.
void Enemy::heal(float amount) {
    if (hp_ <= 0.0f) return;
    hp_ += amount;
    if (hp_ > max_hp_) hp_ = max_hp_;
}

void Enemy::apply_slow(float factor, float duration) {
    slow_factor_ = factor;
    slow_timer_ = duration;
}

// Default on_death : rien.
void Enemy::on_death(std::vector<std::unique_ptr<Enemy>>& /*enemies*/,
                     std::vector<std::unique_ptr<Enemy>>& /*spawn_out*/) {
}

// rendu

void Enemy::render(Renderer& renderer) const {
    if (!is_alive() || reached_exit_) return;

    int size = 36;
    SDL_Rect rect = {
        static_cast<int>(position_.x) - size / 2,
        static_cast<int>(position_.y) - size / 2,
        size, size
    };

    if (sprite_) {
        const double angle_deg = static_cast<double>(facing_angle_) * 180.0 / PI;
        SDL_RenderCopyEx(renderer.get(), sprite_->get(),
                         nullptr, &rect,
                         angle_deg, nullptr, SDL_FLIP_NONE);
    } else {
        switch (type_) {
            case EnemyType::Regular: SDL_SetRenderDrawColor(renderer.get(),   0, 200,   0, 255); break;
            case EnemyType::Fast:    SDL_SetRenderDrawColor(renderer.get(), 255, 255,   0, 255); break;
            case EnemyType::Strong:  SDL_SetRenderDrawColor(renderer.get(), 200,   0,   0, 255); break;
            case EnemyType::Armored: SDL_SetRenderDrawColor(renderer.get(), 100, 100, 100, 255); break;
            case EnemyType::Heli:    SDL_SetRenderDrawColor(renderer.get(),   0, 200, 200, 255); break;
            case EnemyType::Jet:     SDL_SetRenderDrawColor(renderer.get(),   0, 100, 255, 255); break;
        }
        SDL_RenderFillRect(renderer.get(), &rect);
    }

    if (hp_ < max_hp_) {
        int bar_width = size;
        int bar_height = 3;
        int bar_x = rect.x;
        int bar_y = rect.y - bar_height - 2;

        SDL_SetRenderDrawColor(renderer.get(), 200, 0, 0, 255);
        SDL_Rect background = {bar_x, bar_y, bar_width, bar_height};
        SDL_RenderFillRect(renderer.get(), &background);

        SDL_SetRenderDrawColor(renderer.get(), 0, 200, 0, 255);
        int fill = static_cast<int>(bar_width * (hp_ / max_hp_));
        SDL_Rect fg = {bar_x, bar_y, fill, bar_height};
        SDL_RenderFillRect(renderer.get(), &fg);
    }
}

// Constructeurs des types derives

Regular::Regular(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Regular, 100.0f, 80.0f, 0.0f, false, 10, path) {}

// Ctor de split : memes stats que Regular standard, depart en plein chemin.
Regular::Regular(const std::vector<Vec2>& path, Vec2 start_pos, int start_waypoint)
    : Enemy(EnemyType::Regular, 100.0f, 80.0f, 0.0f, false, 10,
            path, start_pos, start_waypoint) {}

Fast::Fast(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Fast, 60.0f, 150.0f, 0.0f, false, 12, path) {}

Strong::Strong(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Strong, 250.0f, 50.0f, 0.1f, false, 25, path) {}

// Strong split : 2 Regular au meme point de progression. path(), position() et
// current_waypoint() sont les accesseurs protected de Enemy, appelables via this.
void Strong::on_death(std::vector<std::unique_ptr<Enemy>>& /*enemies*/,
                      std::vector<std::unique_ptr<Enemy>>& spawn_out) {
    constexpr int SPLIT_COUNT = 2;
    for (int i = 0; i < SPLIT_COUNT; ++i) {
        spawn_out.push_back(std::make_unique<Regular>(
            path(), position(), current_waypoint()));
    }
}

Armored::Armored(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Armored, 180.0f, 60.0f, 0.5f, false, 20, path) {}

// Regen passive : applique heal() avant le deplacement. Le guard is_alive()
// evite un appel inutile (heal() court-circuite aussi les morts, mais c'est
// plus clair de ne pas appeler).
void Armored::update(float delta) {
    if (is_alive() && !has_reached_exit()) {
        heal(ARMORED_REGEN_PER_SEC * delta);
    }
    Enemy::update(delta);
}

Heli::Heli(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Heli, 80.0f, 100.0f, 0.0f, true, 15, path) {}

// Aura de soin : +30 HP aux Heli/Jet vivants a moins de 150 px.
// !is_alive() ecarte le Heli mourant (hp=0) et tout autre mourant de la meme frame.
void Heli::on_death(std::vector<std::unique_ptr<Enemy>>& enemies,
                    std::vector<std::unique_ptr<Enemy>>& /*spawn_out*/) {
    const Vec2 here = position();
    const float radius_sq = HELI_AURA_RADIUS * HELI_AURA_RADIUS;

    for (auto& e : enemies) {
        if (!e->is_alive()) continue;
        const EnemyType t = e->type();
        if (t != EnemyType::Heli && t != EnemyType::Jet) continue;
        if (e->position().distance_squared_to(here) > radius_sq) continue;
        e->heal(HELI_AURA_HEAL);
    }
}

Jet::Jet(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Jet, 50.0f, 200.0f, 0.0f, true, 18, path) {}

void Jet::apply_slow(float /*factor*/, float /*duration*/) {
}

void Enemy::set_sprite(std::shared_ptr<Texture> sprite) {
    sprite_ = std::move(sprite);
}

EnemyStats Enemy::base_stats_of(EnemyType type) {
    switch (type) {
        case EnemyType::Regular: return {100.0f,  80.0f, 10, false};
        case EnemyType::Fast:    return { 60.0f, 150.0f, 12, false};
        case EnemyType::Strong:  return {250.0f,  50.0f, 25, false};
        case EnemyType::Armored: return {180.0f,  60.0f, 20, false};
        case EnemyType::Heli:    return { 80.0f, 100.0f, 15, true};
        case EnemyType::Jet:     return { 50.0f, 200.0f, 18, true};
    }
    return {};
}
