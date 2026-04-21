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
        /// @brief Constructeur de base, appele par chaque type derive
    /// @param type Identifiant du type d'ennemi
    /// @param max_hp Points de vie maximum
    /// @param speed Vitesse en pixels par seconde
    /// @param armor Facteur de reduction de degats (0.0 = aucune, 0.5 = 50%)
    /// @param flying true si l'ennemi vole (ignore les tours non-antiair)
    /// @param reward Argent gagne par le joueur quand cet ennemi meurt
    /// @param path Reference vers le chemin ordonne de waypoints
    Enemy(EnemyType type, float max_hp, float speed, float armor, bool flying, int reward, 
        const std::vector<Vec2>& path);

    /// @brief Destructueur virtuel pour polymorphisme
    virtual ~Enemy() = default;

    /// @brief non copiable
    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;

    /// @brief Met a jour la position le long du chemin
    /// @param delta Temps ecoule depuuis la dernier frame en secondes
    void update(float delta);

    /// @brief Dessine l'ennemi et sa barre de vie
    /// @param renderer Le renderer SDL
    virtual void render(Renderer& renderer) const;

    // accesseurs
    
    bool is_alive() const;
    bool has_reached_exit() const;
    Vec2 position() const;
    EnemyType type() const;
    float hp() const;
    float max_hp() const;
    float armor() const;
    bool is_flying() const;
    int reward() const;
 
    /// @brief Angle d'orientation du sprite en radians( 0 = vers la droite)
    ///         suit la direction du waypoint courant se fige quand l ennemi
    ///         atteint la sorti ou meurt
    float facing_angle() const;


    /// @brief Applique des degats en tenant compte de l'armure
    /// @param amount Degats bruts AVANT reduction
    void take_damage(float amount);

    /// @brief Applique un effet de ralentissement
    /// @param factor Multiplicateur de vitesse (de 0 a 1)
    /// @param duration Duree en secondes
    /// @note Virtuel : Jet override en no-operation (immunite au Freezing).
    virtual void apply_slow(float factor, float duration);

    /// @brief Stats de base d'un type d'ennemi sans instance prealable.
    ///        Pendant symetrique de Tower::base_stats_of pour le bestiaire HUD.
    ///        Les valeurs retournees doivent rester synchrones avec les
    ///        constructeurs derives (Regular, Fast, Strong, Armored, Heli, Jet).
    /// @param type Type a interroger
    static EnemyStats base_stats_of(EnemyType type);

    /// @brief Associe un sprite a l'ennemi. Non-possessive : plusieurs ennemis
    ///        du meme type partagent la meme texture.
    void set_sprite(std::shared_ptr<Texture> sprite);

private:
    EnemyType type_;
    float hp_;
    float max_hp_;
    float speed_;
    float base_speed_; ///< vitesse originale, on la prend pour restaurer apres slow
    float armor_;
    bool flying_;
    int reward_;

    Vec2 position_;
    int current_waypoint_ = 0;
    bool reached_exit_ = false;

    const std::vector<Vec2>& path_; ///< ref vers le chemin de la map
    std::shared_ptr<Texture> sprite_;   ///< nullable : fallback rectangle si nul

    // effet de ralentissement
    float slow_factor_ = 1.0f;   ///< 1.0 = pas de slow
    float slow_timer_ = 0.0f;    ///< temps restant du slow

    //oreintation
    float facing_angle_ = 0.0f;  ///< recalcule en fin d'update selon le waypoint
};

/// @brief Ennemi equilibre, stats de reference
class Regular : public Enemy {
public:
    explicit Regular(const std::vector<Vec2>& path);
};

/// @brief Ennemi rapide mais fragile
class Fast : public Enemy {
public:
    explicit Fast(const std::vector<Vec2>& path);
};

/// @brief Ennemi lent avec beaucoup de HP
class Strong : public Enemy {
public:
    explicit Strong(const std::vector<Vec2>& path);
};

/// @brief Ennemi avec forte reduction de degats
class Armored : public Enemy {
public:
    explicit Armored(const std::vector<Vec2>& path);
};

/// @brief Ennemi volant, moderement rapide
class Heli : public Enemy {
public:
    explicit Heli(const std::vector<Vec2>& path);
};

/// @brief Ennemi volant tres rapide mais fragile, immune au Freezing
class Jet : public Enemy {
public:
    explicit Jet(const std::vector<Vec2>& path);

    /// @brief No-operation: le Jet ignore les ralentissements.
    void apply_slow(float factor, float duration) override;
};

#endif