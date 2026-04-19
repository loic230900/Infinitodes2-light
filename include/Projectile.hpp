#ifndef PROJECTILE_HPP
#define PROJECTILE_HPP

#include "Vec2.hpp"
#include <vector>
#include <memory>

class Enemy;
class Renderer;

/// @brief Projectile a tete chercheuse: vise un ennemi observe sans possession,
///        applique des degats a l'impact. Classe de base de la hierarchie.
class Projectile {
public:
    /// @brief Cree un projectile ciblant un ennemi
    /// @param position Position initiale (typiquement le centre de la tour)
    /// @param target Ennemi observe, re-valide a chaque frame
    /// @param speed Vitesse de deplacement en pixels par seconde
    /// @param damage Degats infliges a l'impact
    Projectile(Vec2 position, Enemy* target, float speed, float damage);

    /// @brief Destructeur virtuel pour polymorphisme
    virtual ~Projectile() = default;

    /// @brief Non copiable: etat mutable et ressource unique
    Projectile(const Projectile&) = delete;
    Projectile& operator=(const Projectile&) = delete;

    /// @brief Avance le projectile vers sa cible, gere l'impact et la disparition
    /// @param delta Temps ecoule depuis la derniere frame en secondes
    /// @param enemies Liste des ennemis vivants, pour re-valider la cible
    void update(float delta,
                const std::vector<std::unique_ptr<Enemy>>& enemies);

    /// @brief Dessine le projectile
    /// @param renderer Le renderer SDL
    virtual void render(Renderer& renderer) const;

    bool is_alive() const;
    Vec2 position() const;

protected:
    /// @brief Effet applique a l'ennemi a l'impact
    ///        Par defaut : degats simples. Override pour effets supplementaires.
    /// @param target Ennemi touche
    virtual void on_hit(Enemy& target);

    Vec2 position_;
    Enemy* target_;   ///< re-valide chaque frame
    float speed_;
    float damage_;
    bool alive_ = true;

    static constexpr float HIT_RADIUS = 8.0f;   ///< distance d'impact en pixels
};

/// @brief Projectile qui applique degats et ralentissement a l'impact
class SlowProjectile : public Projectile {
public:
    /// @brief Cree un projectile ralentissant
    /// @param position Position initiale
    /// @param target Ennemi cible
    /// @param speed Vitesse
    /// @param damage Degats a l'impact
    /// @param slow_factor Multiplicateur de vitesse applique (0.0 a 1.0)
    /// @param slow_duration Duree du ralentissement en secondes
    SlowProjectile(Vec2 position, Enemy* target, float speed, float damage,
                   float slow_factor, float slow_duration);

protected:
    void on_hit(Enemy& target) override;

private:
    float slow_factor_;
    float slow_duration_;
};

#endif
