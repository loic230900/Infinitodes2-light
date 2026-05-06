#ifndef PROJECTILE_HPP
#define PROJECTILE_HPP

#include "Vec2.hpp"
#include <limits>
#include <vector>
#include <memory>

class Enemy;
class Renderer;
class Tower;

/// @brief Projectile a tete chercheuse: vise un ennemi observe sans possession,
///        applique des degats a l'impact. Classe de base de la hierarchie.
class Projectile {
public:
    /// @brief Cree un projectile ciblant un ennemi
    /// @param position Position initiale (typiquement le centre de la tour)
    /// @param target Ennemi observe, re-valide a chaque frame
    /// @param speed Vitesse de deplacement en pixels par seconde
    /// @param damage Degats infliges a l'impact
    /// @param origin Tour d'origine non-proprietaire ; nullptr admis (projectile orphelin)
    Projectile(Vec2 position, Enemy* target, float speed, float damage,
               Tower* origin = nullptr);

    /// @brief Destructeur virtuel pour polymorphisme
    virtual ~Projectile() = default;

    /// @brief Non copiable
    Projectile(const Projectile&) = delete;
    Projectile& operator=(const Projectile&) = delete;

    /// @brief Avance le projectile vers sa cible, gere l'impact et la disparition.
    ///        Virtual pour permettre aux derives (PenetrationProjectile) de
    ///        continuer apres l'impact au lieu de mourir.
    /// @param delta Temps ecoule depuis la derniere frame en secondes
    /// @param enemies Liste des ennemis vivants, pour re-valider la cible
    virtual void update(float delta,
                        const std::vector<std::unique_ptr<Enemy>>& enemies);

    /// @brief Dessine le projectile
    virtual void render(Renderer& renderer) const;

    bool is_alive() const;
    Vec2 position() const;

protected:
    /// @brief Effet applique a l'ennemi a l'impact, avec acces a la liste complete
    ///        des ennemis pour les variantes AOE. Par defaut : degats simples
    ///        + XP a l'origine si l'ennemi meurt.
    /// @param target Ennemi touche en cible primaire
    /// @param enemies Liste des ennemis vivants (utilise par AOE, ignore par defaut)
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

/// @brief Projectile AOE : applique des degats a tous les ennemis dans un rayon
///        autour de la cible primaire. Cannon en emet a partir du tier 1.
class AoeProjectile : public Projectile {
public:
    /// @param aoe_radius Rayon de splash en pixels autour du point d'impact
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
    /// @param max_penetration Nb d'ennemis traverses en plus de la cible primaire
    PenetrationProjectile(Vec2 position, Enemy* target, float speed, float damage,
                          int max_penetration, Tower* origin = nullptr);

    /// @brief Override complet : ne meurt pas au premier impact, cherche
    ///        la prochaine cible et continue jusqu'a max_penetration impacts.
    void update(float delta,
                const std::vector<std::unique_ptr<Enemy>>& enemies) override;

private:
    /// @brief Cherche la prochaine cible dans la direction de vol.
    ///        Filtre : non encore touchee, vivante, dans le cone avant.
    Enemy* find_next_target(const std::vector<std::unique_ptr<Enemy>>& enemies) const;

    int max_penetration_;
    int impacts_done_  = 0;
    Vec2 last_direction_{1.0f, 0.0f};
    std::vector<const Enemy*> already_hit_;  ///< raw observation, pas d'ownership
};

#endif
