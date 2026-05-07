#ifndef MODIFIER_HPP
#define MODIFIER_HPP

#include "Vec2.hpp"
#include <memory>
#include <vector>

class Renderer;
class Tower;

/// @brief Types de modificateurs posables sur la carte
enum class ModifierType {
    Damage,
    Range,
    AttackSpeed
};

/// @brief Modificateur posable sur la carte qui booste les tours adjacentes.
///        Rayon d'effet RADIUS px, rendu carre SIZE x SIZE px.
class Modifier {
public:
    static constexpr float RADIUS = 96.0f;
    static constexpr int SIZE = 40;

    Modifier(Vec2 position, ModifierType type);
    virtual ~Modifier() = default;

    Modifier(const Modifier&) = delete;
    Modifier& operator=(const Modifier&) = delete;

    Vec2 position() const;
    ModifierType type() const;

    /// @brief Chaque sous-classe touche exactement un multiplicateur.
    virtual void apply(float& damage_mult, float& range_mult,
                       float& attack_speed_mult) const = 0;

    void render(Renderer& renderer) const;

    /// @brief Vrai si la tour est dans le rayon RADIUS.
    bool affects(const Tower& tower) const;

    static std::unique_ptr<Modifier> create(ModifierType type, Vec2 position);
    static int cost_of(ModifierType type);

    /// @brief Cercle de portee, couleur derivee du type. Mode placement + survol.
    static void draw_radius_circle(Renderer& renderer, Vec2 center, ModifierType type);

    /// @brief Apercu carre semi-transparent a la souris en mode placement.
    static void draw_ghost(Renderer& renderer, Vec2 center, ModifierType type);

protected:
    Vec2 position_;
    ModifierType type_;
};

/// @brief +25% degats aux tours adjacentes.
class DamageBoost : public Modifier {
public:
    explicit DamageBoost(Vec2 position);
    void apply(float& damage_mult, float& range_mult,
               float& attack_speed_mult) const override;
};

/// @brief +20% portee aux tours adjacentes.
class RangeBoost : public Modifier {
public:
    explicit RangeBoost(Vec2 position);
    void apply(float& damage_mult, float& range_mult,
               float& attack_speed_mult) const override;
};

/// @brief +20% cadence de tir aux tours adjacentes.
class AttackSpeedBoost : public Modifier {
public:
    explicit AttackSpeedBoost(Vec2 position);
    void apply(float& damage_mult, float& range_mult,
               float& attack_speed_mult) const override;
};

#endif
