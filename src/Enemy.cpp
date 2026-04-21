#include "Enemy.hpp"
#include "Renderer.hpp"
#include <SDL2/SDL.h>
#include "Texture.hpp"

namespace {
    constexpr float PI = 3.14159265358979323846f;
}

//constructeur de base 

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
    // orientation initiale : direction vers le premier waypoint significatif
    // (position_ == path[0] au depart, donc on saute a path[1])
    if (path.size() >= 2) {
        facing_angle_ = (path[1] - path[0]).angle();
    }
}

// deplacement

void Enemy::update(float delta) {
    if(reached_exit_ || !is_alive()) return;

    // capturer la vitesse effective AVANT de decrementer le timer
    float effective_speed = speed_ * slow_factor_;

    // gestion du slow
    if (slow_timer_ > 0.0f) {
        slow_timer_ -= delta;
        if (slow_timer_ <= 0.0f) {
            slow_factor_ = 1.0f;
        }
    }
    float remaining = effective_speed * delta; // distance que l'ennemi peut parcourir pendant ce frame

    while (remaining > 0.0f && current_waypoint_ < static_cast<int>(path_.size())) {
        Vec2 target = path_[current_waypoint_];
        Vec2 direction = target - position_; //directtion est un vecteur de position a target, 
        float dist = direction.length(); // on prend sa longueur pour savoir a quelle distance est le target

        // si distance est plus petite que ce qu'on peut parcourir, on arrive au target et on passe au suivant
        if (dist <= remaining) {
            position_ = target;
            remaining -= dist;
            ++current_waypoint_;
        } else {
            position_ += direction.normalized() * remaining; // normaized pour avoir un vecteur de direction unitaire, on le multiplie par la distance qu'on peut parcourir
            remaining = 0.0f;
        }
    } 

    // si on a depasse le dernier waypoint, on considere que l'ennemi a atteint la sortie
    if (current_waypoint_ >= static_cast<int>(path_.size())) {
        reached_exit_ = true;
    }

    // orientation : direction vers le waypoint courant en fin d'update
    // (position_ et current_waypoint_ sont a jour apres le mouvement).
    // Si sorti, on garde le dernier facing_angle_ (pas de div par zero).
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

// interaction combat

void Enemy::take_damage(float amount) {
    float effective_damage = amount * (1.0f - armor_);
    hp_ -= effective_damage;
    if (hp_ < 0.0f) hp_ = 0.0f;
}

void Enemy::apply_slow(float factor, float duration) {
    slow_factor_ = factor;
    slow_timer_ = duration;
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

    // barre de vie: dessinee par-dessus sprite ou rectangle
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
// Chaque constructeur appelle le constructeur de base avec les attributs spécifiques
// à ce type d'ennemi (hp, speed, armor, flying , reward)

Regular::Regular(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Regular, 100.0f, 80.0f, 0.0f, false, 10, path) {}

Fast::Fast(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Fast, 60.0f, 150.0f, 0.0f, false, 12, path) {}

Strong::Strong(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Strong, 250.0f, 50.0f, 0.1f, false, 25, path) {}

Armored::Armored(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Armored, 180.0f, 60.0f, 0.5f, false, 20, path) {}

Heli::Heli(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Heli, 80.0f, 100.0f, 0.0f, true, 15, path) {}

Jet::Jet(const std::vector<Vec2>& path)
    : Enemy(EnemyType::Jet, 50.0f, 200.0f, 0.0f, true, 18, path) {}

// Jet: immune au Freezing d apres wiki .
// On absorbe l'appel sans toucher a slow_factor_ ni slow_timer_.
void Jet::apply_slow(float /*factor*/, float /*duration*/) {
}

void Enemy::set_sprite(std::shared_ptr<Texture> sprite) {
    sprite_ = std::move(sprite);
}

// Stats de base par type: duplication assumee avec les ctors derives.
// Tout changement de hp/speed/reward/flying doit etre repercute ici aussi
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