#ifndef ENEMY_HPP
#define ENEMY_HPP

#include "Vec2.hpp"
#include <memory>
#include <vector>

class Renderer;
class Texture;

/// @brief Types d'ennemis du jeu
enum class EnemyType {
    Regular,
    Fast,
    Strong,
    Armored,
    Heli,
    Jet
};

/// @brief Stats observables d'un type d'ennemi: exposees a la HUD pour
///        afficher le bestiaire sans instancier d'ennemi (pas de path dummy).
///        Agregat sans invariants, retourne par valeur.
struct EnemyStats {
    float hp;     ///< HP maximum a l'apparition
    float speed;  ///< vitesse de deplacement en px/s
    int   reward; ///< argent credite au joueur a la mort
    bool  flying; ///< vrai si l'ennemi est volant
};

/// @brief Classe de base pour tous les ennemis, gere deplacement, HP, et rendu
class Enemy {
public:
    /// @brief Spawn au debut du path (position = path.front(), waypoint = 0).
    ///        armor : 0.0 = aucune, 0.5 = 50% de reduction.
    Enemy(EnemyType type, float max_hp, float speed, float armor, bool flying, int reward,
        const std::vector<Vec2>& path);

    virtual ~Enemy() = default;

    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;

    /// @brief Avance sur le path. Virtual pour permettre un effet continu
    ///        aux derives (Armored : regen passive).
    virtual void update(float delta);

    /// @brief Dessine l'ennemi et sa barre de vie
    virtual void render(Renderer& renderer) const;

    bool is_alive() const;
    bool has_reached_exit() const;
    Vec2 position() const;
    EnemyType type() const;
    float hp() const;
    float max_hp() const;
    float armor() const;
    bool is_flying() const;
    int reward() const;

    /// @brief Indicateur monotone d'avancement sur le path : plus la valeur
    ///        est grande, plus l'ennemi est proche de la sortie. Utilise par
    ///        les tours pour cibler en priorite l'ennemi le plus avance.
    int progress() const;

    /// @brief Angle d'orientation du sprite en radians (0 = vers la droite)
    float facing_angle() const;

    /// @brief amount = degats bruts avant reduction par l'armure.
    void take_damage(float amount);

    /// @brief Plafonne a max_hp_, no-op sur un mort. Utilise par Armored
    ///        (regen passive) et Heli::on_death (aura de soin).
    void heal(float amount);

    /// @brief factor : multiplicateur de vitesse (0 a 1). Jet override en
    ///        no-op (immunite au Freezing).
    virtual void apply_slow(float factor, float duration);

    /// @brief Hook appele sur chaque ennemi mort, avant l'erase. Permet a
    ///        chaque type de declencher un effet de mort (Strong split,
    ///        Heli aura). Ne PAS push_back dans `enemies` (invalidation).
    ///        Les nouveaux ennemis vont dans `spawn_out`, inseres apres la
    ///        boucle.
    virtual void on_death(std::vector<std::unique_ptr<Enemy>>& enemies,
                          std::vector<std::unique_ptr<Enemy>>& spawn_out);

    /// @brief Stats de base d'un type sans instance prealable
    static EnemyStats base_stats_of(EnemyType type);

    /// @brief Associe un sprite a l'ennemi. Non-possessive.
    void set_sprite(std::shared_ptr<Texture> sprite);

protected:
    /// @brief Ctor d'apparition en plein chemin. Usage : split (Strong ->
    ///        2 Regular), respawn. start_waypoint doit etre l'indice du
    ///        prochain waypoint a atteindre depuis start_pos.
    Enemy(EnemyType type, float max_hp, float speed, float armor, bool flying, int reward,
          const std::vector<Vec2>& path, Vec2 start_pos, int start_waypoint);

    /// @brief Reference vers le path suivi. Protected : expose aux derives
    ///        pour forwarder a un ennemi spawne (Strong::on_death -> Regular).
    const std::vector<Vec2>& path() const;

    /// @brief Index du prochain waypoint a atteindre. Protected : meme raison
    ///        que path(), partage avec les splits pour continuer le chemin.
    int current_waypoint() const;

private:
    EnemyType type_;
    float hp_;
    float max_hp_;
    float speed_;
    float base_speed_;
    float armor_;
    bool flying_;
    int reward_;

    Vec2 position_;
    int current_waypoint_ = 0;
    bool reached_exit_ = false;

    const std::vector<Vec2>& path_;
    std::shared_ptr<Texture> sprite_;

    float slow_factor_ = 1.0f;
    float slow_timer_ = 0.0f;

    float facing_angle_ = 0.0f;
};

/// @brief Ennemi equilibre, stats de reference
class Regular : public Enemy {
public:
    explicit Regular(const std::vector<Vec2>& path);

    /// @brief Ctor de split : apparait en plein chemin, continue le path
    ///        a partir de start_waypoint. Utilise par Strong::on_death.
    Regular(const std::vector<Vec2>& path, Vec2 start_pos, int start_waypoint);
};

/// @brief Ennemi rapide mais fragile
class Fast : public Enemy {
public:
    explicit Fast(const std::vector<Vec2>& path);
};

/// @brief Ennemi lent avec beaucoup de HP. A sa mort, se scinde en 2 Regular
///        sur la position courante (split).
class Strong : public Enemy {
public:
    explicit Strong(const std::vector<Vec2>& path);

    /// @brief Split : pousse 2 Regular sur (position, waypoint) courants.
    void on_death(std::vector<std::unique_ptr<Enemy>>& enemies,
                  std::vector<std::unique_ptr<Enemy>>& spawn_out) override;
};

/// @brief Ennemi a forte armure. Regenere passivement ses HP.
class Armored : public Enemy {
public:
    explicit Armored(const std::vector<Vec2>& path);

    /// @brief Override : regen passive avant le deplacement, puis Enemy::update.
    void update(float delta) override;
};

/// @brief Ennemi volant moderement rapide. A sa mort, soigne les Heli/Jet voisins.
class Heli : public Enemy {
public:
    explicit Heli(const std::vector<Vec2>& path);

    /// @brief Aura de soin : +30 HP aux Heli/Jet vivants a moins de 150 px.
    void on_death(std::vector<std::unique_ptr<Enemy>>& enemies,
                  std::vector<std::unique_ptr<Enemy>>& spawn_out) override;
};

/// @brief Ennemi volant tres rapide mais fragile, immune au Freezing
class Jet : public Enemy {
public:
    explicit Jet(const std::vector<Vec2>& path);

    /// @brief No-operation: le Jet ignore les ralentissements.
    void apply_slow(float factor, float duration) override;
};

#endif
