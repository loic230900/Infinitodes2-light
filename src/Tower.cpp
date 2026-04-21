#include "Tower.hpp"
#include "Projectile.hpp"
#include "Renderer.hpp"
#include "Texture.hpp"
#include "Font.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>


namespace {
    // pi en float, defini localement pour eviter la dependance a M_PI
    constexpr float PI = 3.14159265358979323846f;
}

//constructeur de base

Tower::Tower(TowerType type, Vec2 position, float range, float damage, float attack_speed,
             float rotation_speed, float projectile_speed, int cost)
    :type_(type)
    ,position_(position)
    ,range_(range)
    ,damage_(damage)
    ,attack_speed_(attack_speed)
    ,rotation_speed_(rotation_speed)
    ,projectile_speed_(projectile_speed)
    ,cost_(cost)
{}

// mise a jour: cibble, rotation, cooldown 

void Tower::update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                   std::vector<std::unique_ptr<Projectile>>& projectiles) {
    if (attack_cooldown_ > 0.0f) {
        attack_cooldown_ -= delta;
    }

    //trouver premier ennemi cible dans la porte
    //comparaison en distance au carre pour eviter sqrt
    const float range_sq = range_ * range_;
    auto it = std::find_if(enemies.begin(), enemies.end(),
        [this, range_sq](const std::unique_ptr<Enemy>& e) {
            if (!e->is_alive() || e->has_reached_exit()) return false;
            if (!can_target(*e)) return false;
            return position_.distance_squared_to(e->position()) <= range_sq;
        });
    
    if(it == enemies.end()) return;

    Enemy* target = it->get();

    //orientation: tourner vers cible , limite par rotation speed
    const Vec2 to_target = target->position() - position_;
    const float target_angle = to_target.angle();

    float diff = target_angle - current_angle_;
    while (diff > PI) diff -= 2.0f * PI;
    while (diff < -PI) diff += 2.0f * PI;

    const float max_step = rotation_speed_ * delta;
    const bool aligned = std::abs(diff) <= max_step;
    if (aligned) {
        current_angle_ = target_angle;
    } else {
        current_angle_ += (diff > 0.0f ? max_step : -max_step);
    }

    // tir si aligne et cooldown ecoule
    if (aligned && attack_cooldown_ <= 0.0f) {
        projectiles.push_back(emit_projectile(target));
        attack_cooldown_ = 1.0f / attack_speed_;
    }

}

// ciblage par defaut

bool Tower::can_target(const Enemy&) const {
    return true;
}

//rendu : carre colore + indicateur  de direction

void Tower::render(Renderer& renderer) const {
    const int size = 40;
    SDL_Rect rect = {
        static_cast<int>(position_.x) - size / 2,
        static_cast<int>(position_.y) - size / 2,
        size,size
    };

    if (sprite_) {
        // rotation native: current_angle_ est en radians, SDL attend des degres
        const double angle_deg = static_cast<double>(current_angle_) * 180.0 / PI;
        SDL_RenderCopyEx(renderer.get(), sprite_->get(),
                         nullptr, &rect,
                         angle_deg,
                         nullptr,             // centre de rotation = centre du rect (defaut)
                         SDL_FLIP_NONE);
    } else {
        // fallback rectangle colore: compatible si le PNG manque ou en test
        switch (type_) {
            case TowerType::Basic:    SDL_SetRenderDrawColor(renderer.get(),  80, 180,  80, 255); break;
            case TowerType::Sniper:   SDL_SetRenderDrawColor(renderer.get(), 180, 180,  80, 255); break;
            case TowerType::Cannon:   SDL_SetRenderDrawColor(renderer.get(), 180,  80,  80, 255); break;
            case TowerType::Freezing: SDL_SetRenderDrawColor(renderer.get(),  80, 180, 220, 255); break;
            case TowerType::Antiair:  SDL_SetRenderDrawColor(renderer.get(), 140,  80, 200, 255); break;
        }
        SDL_RenderFillRect(renderer.get(), &rect);

        SDL_SetRenderDrawColor(renderer.get(), 20, 20, 20, 255);
        const int cx = static_cast<int>(position_.x);
        const int cy = static_cast<int>(position_.y);
        const int tx = cx + static_cast<int>(std::cos(current_angle_) * (size / 2));
        const int ty = cy + static_cast<int>(std::sin(current_angle_) * (size / 2));
        SDL_RenderDrawLine(renderer.get(), cx, cy, tx, ty);
    }

    // label "Niv .X" au-dessus de la tour, uniquement si upgrade effectue et police dispo.
    // Re-rasterisation par frame : negligeable pour le nombre de tours en jeu.
    if (upgrade_level_ > 0 && font_) {
        const std::string label = "Niv ." + std::to_string(upgrade_level_);
        SDL_Color white{255, 255, 255, 255};
        SDL_Surface* surf = TTF_RenderUTF8_Solid(font_->get(), label.c_str(), white);
        if (surf) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer.get(), surf);
            if (tex) {
                SDL_Rect dst = {
                    rect.x + size - surf->w - 2,
                    rect.y - surf->h - 1,
                    surf->w, surf->h
                };
                // fond noir semi-transparent pour la lisibilite sur sprite clair
                SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 180);
                SDL_RenderFillRect(renderer.get(), &dst);
                SDL_RenderCopy(renderer.get(), tex, nullptr, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    }
}

// accesseurs
Vec2 Tower::position() const { return position_; }
TowerType Tower::type() const { return type_; }
float Tower::range() const { return range_; }
float Tower::damage() const { return damage_; }
int Tower::cost() const { return cost_; }


// fabrique

std::unique_ptr<Tower> Tower::create(TowerType type, Vec2 position) {
    switch (type) {
        case TowerType::Basic:    return std::make_unique<Basic>(position);
        case TowerType::Sniper:   return std::make_unique<Sniper>(position);
        case TowerType::Cannon:   return std::make_unique<Cannon>(position);
        case TowerType::Freezing: return std::make_unique<Freezing>(position);
        case TowerType::Antiair:  return std::make_unique<Antiair>(position);
    }
    return std::make_unique<Basic>(position);
}

int Tower::cost_of(TowerType type) {
    switch (type) {
        case TowerType::Basic:    return 50;
        case TowerType::Sniper:   return 100;
        case TowerType::Cannon:   return 120;
        case TowerType::Freezing: return 80;
        case TowerType::Antiair:  return 90;
    }
    return 0;
}

// emission du projectile par defaut : Projectile basique

std::unique_ptr<Projectile> Tower::emit_projectile(Enemy* target) const {
    return std::make_unique<Projectile>(position_, target, projectile_speed_, damage_);
}

// constructeurs des types derives : stats specifiques passees a la base
// Chaque constructeur appelle Tower avec les valeurs qui caracterisent ce type

Basic::Basic(Vec2 position)
    : Tower(TowerType::Basic, position,
            150.0f, 15.0f, 1.0f, 4.0f, 300.0f, 50) {}

Sniper::Sniper(Vec2 position)
    : Tower(TowerType::Sniper, position,
            400.0f, 60.0f, 0.4f, 2.0f, 600.0f, 100) {}

Cannon::Cannon(Vec2 position)
    : Tower(TowerType::Cannon, position,
            130.0f, 40.0f, 0.6f, 2.5f, 200.0f, 120) {}

Freezing::Freezing(Vec2 position)
    : Tower(TowerType::Freezing, position,
            140.0f, 5.0f, 1.2f, 4.0f, 250.0f, 80) {}

Antiair::Antiair(Vec2 position)
    : Tower(TowerType::Antiair, position,
            200.0f, 25.0f, 1.0f, 5.0f, 500.0f, 90) {}

bool Antiair::can_target(const Enemy& enemy) const {
    return enemy.is_flying();
}

// Freezing : emet un SlowProjectile au lieu d'un Projectile basique
std::unique_ptr<Projectile> Freezing::emit_projectile(Enemy* target) const {
    return std::make_unique<SlowProjectile>(position_, target, projectile_speed_, damage_,
                                            0.5f,    // vitesse divisee par 2
                                            2.0f);   // pendant 2 secondes
}

// upgrade: interrogation

bool Tower::can_upgrade() const {
    return upgrade_level_ < MAX_UPGRADE_LEVEL;
}

int Tower::upgrade_level() const {
    return upgrade_level_;
}

int Tower::upgrade_cost() const {
    if (!can_upgrade()) return 0;
    return cost_ * (upgrade_level_ + 1) / 2;
}

// upgrade: application

void Tower::upgrade() {
    if (!can_upgrade()) return;

    damage_       *= UPGRADE_DAMAGE_MULT;
    range_        *= UPGRADE_RANGE_MULT;
    attack_speed_ *= UPGRADE_ATTACK_SPEED_MULT;
    ++upgrade_level_;
}

void Tower::set_sprite(std::shared_ptr<Texture> sprite) {
    sprite_ = std::move(sprite);
}

void Tower::set_font(std::shared_ptr<Font> font) {
    font_ = std::move(font);
}

//stats: snapshot courant et preview d'upgrade

TowerStats Tower::stats() const {
    return {damage_, range_, attack_speed_, projectile_speed_};
}

TowerStats Tower::next_level_stats() const{
    if (!can_upgrade()) return stats();
    return {
        damage_ * UPGRADE_DAMAGE_MULT,
        range_ * UPGRADE_RANGE_MULT,
        attack_speed_ * UPGRADE_ATTACK_SPEED_MULT,
        projectile_speed_  //non affecte pour l'instant
    };
}

TowerStats Tower::base_stats_of(TowerType type) {
    //passe parla fabrique: evite de dupliquer les constantes des 
    //functors derives. L'unique_ptr temporaire est detruit en fin
    // d'expression, TowerStats retourne par valeur 
    return create(type, {0.0f,0.0f})->stats();
}