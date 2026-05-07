#ifndef PROJECTILE_HPP
#define PROJECTILE_HPP

#include "Vec2.hpp"
#include <limits>
#include <vector>
#include <memory>

class Enemy;
class Renderer;
class Tower;

/// @brief Projectile a tete chercheuse : vise un ennemi observe sans possession,
///        applique des degats a l'impact. Base de la hierarchie.
class Projectile {
public:
    /// @brief origin = tour d'origine non-proprietaire ; nullptr accepte
    ///        (projectile orphelin, pas de credit XP).
    Projectile(Vec2 position, Enemy* target, float speed, float damage,
               Tower* origin = nullptr);

    virtual ~Projectile() = default;

    Projectile(const Projectile&) = delete;
    Projectile& operator=(const Projectile&) = delete;

    /// @brief Virtual pour les derives (PenetrationProjectile continue apres
    ///        l'impact au lieu de mourir).
    virtual void update(float delta,
                        const std::vector<std::unique_ptr<Enemy>>& enemies);

    virtual void render(Renderer& renderer) const;

    bool is_alive() const;
    Vec2 position() const;

protected:
    /// @brief Effet a l'impact : degats + XP a l'origine si kill. Override
    ///        par les variantes AOE / slow / penetration.
    virtual void apply_impact(Enemy& target,
                              const std::vector<std::unique_ptr<Enemy>>& enemies);

    Vec2 position_;
    Enemy* target_;   ///< re-valide chaque frame
    Tower* origin_;   ///< non-proprietaire, nullable
    float speed_;
    float damage_;
    bool alive_ = true;

    static constexpr float HIT_RADIUS = 8.0f;
};

/// @brief Projectile qui applique degats et ralentissement a l'impact
class SlowProjectile : public Projectile {
public:
    SlowProjectile(Vec2 position, Enemy* target, float speed, float damage,
                   float slow_factor, float slow_duration,
                   Tower* origin = nullptr);

protected:
    void apply_impact(Enemy& target,
                      const std::vector<std::unique_ptr<Enemy>>& enemies) override;

private:
    float slow_factor_;
    float slow_duration_;
};

/// @brief Projectile AOE : degats a tous les ennemis dans un rayon autour de
///        la cible primaire. Cannon en emet a partir du tier 1.
class AoeProjectile : public Projectile {
public:
    AoeProjectile(Vec2 position, Enemy* target, float speed, float damage,
                  float aoe_radius, Tower* origin = nullptr);

protected:
    void apply_impact(Enemy& target,
                      const std::vector<std::unique_ptr<Enemy>>& enemies) override;

private:
    float aoe_radius_;
};

/// @brief Projectile penetrant : continue apres impact, traverse jusqu'a
///        max_penetration ennemis additionnels. Sniper en emet au tier 1.
class PenetrationProjectile : public Projectile {
public:
    PenetrationProjectile(Vec2 position, Enemy* target, float speed, float damage,
                          int max_penetration, Tower* origin = nullptr);

    /// @brief Override complet : ne meurt pas au premier impact, cherche
    ///        la prochaine cible jusqu'a max_penetration impacts.
    void update(float delta,
                const std::vector<std::unique_ptr<Enemy>>& enemies) override;

private:
    /// @brief Filtre : non touchee, vivante, dans le cone avant.
    Enemy* find_next_target(const std::vector<std::unique_ptr<Enemy>>& enemies) const;

    int max_penetration_;
    int impacts_done_ = 0;
    Vec2 last_direction_{1.0f, 0.0f};
    std::vector<const Enemy*> already_hit_;  ///< raw observation, pas d'ownership
};

#endif
