#ifndef TOWER_HPP
#define TOWER_HPP

#include "Vec2.hpp"
#include "Enemy.hpp"
#include <vector>
#include <memory>

class Renderer;
class Projectile;
class Texture;
class Font;

/// @brief Types de tours du jeu
enum class TowerType {
    Basic,
    Sniper,
    Cannon,
    Freezing,
    Antiair
};

/// @brief Stats observables d'une tour: exposees a la HUD pour l'affichage
///         courant, la preview upgrade, et la comparaison avant placement,
///         Agregat sans invariants
struct TowerStats{
    float damage;
    float range;
    float attack_speed;     ///< tirs par seconde
    float projectile_speed; ///< px/s
};


/// @brief Classe de base pour toutes les tours : stats, ciblage, rotation, rendu
class Tower {
public:
    /// @brief Constructeur de base, appele par chaque type derive
    /// @param type Identifiant du type de tour
    /// @param position Centre de la tour en coordonnees pixel
    /// @param range Portee de detection en pixels
    /// @param damage Degats infliges par projectile
    /// @param attack_speed Cadence de tir en attaques par seconde
    /// @param rotation_speed Vitesse de rotation en radians par seconde
    /// @param projectile_speed Vitesse des projectiles en pixels par seconde
    /// @param cost Cout de construction en argent
    Tower(TowerType type, Vec2 position,
          float range, float damage, float attack_speed,
          float rotation_speed, float projectile_speed, int cost);

    /// @brief Destructeur virtuel pour polymorphisme
    virtual ~Tower() = default;

    /// @brief Non copiable : etat mutable et ressource unique
    Tower(const Tower&) = delete;
    Tower& operator=(const Tower&) = delete;

    /// @brief Met a jour la rotation, le cooldown, et declenche le tir
    /// @param delta Temps ecoule depuis la derniere frame en secondes
    /// @param enemies Ennemis vivants presents sur la carte
    /// @param projectiles Liste des projectiles en vol, dans laquelle la tour pousse ses nouveaux tirs
    virtual void update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                        std::vector<std::unique_ptr<Projectile>>& projectiles);

    /// @brief Dessine la tour et un indicateur d'orientation
    /// @param renderer Le renderer SDL
    virtual void render(Renderer& renderer) const;

    /// @brief Vrai si la tour est autorisee a cibler cet ennemi
    /// @param enemy Ennemi candidat
    virtual bool can_target(const Enemy& enemy) const;

    /// @brief Construit le projectile emis par cette tour vers une cible
    ///        Override par les dérivées pour des projectiles speciaux
    /// @param target Ennemi cible observe
    virtual std::unique_ptr<Projectile> emit_projectile(Enemy* target) const;

    // accesseurs

    Vec2 position() const;
    TowerType type() const;
    float range() const;
    float damage() const;
    int cost() const;

    /// @brief Associe un sprite a la tour. Non-possessive: plusieurs tours
    ///        peuvent partager la meme texture via le TextureManager.
    void set_sprite(std::shared_ptr<Texture> sprite);

    /// @brief Associe la police pour le label "Niv .X". Nullable : pas de texte si nulle.
    ///        Partagee entre toutes les tours (meme shared_ptr depuis Game).
    void set_font(std::shared_ptr<Font> font);

    /// @brief Fabrique une tour du type demande
    /// @param type Type de tour a construire
    /// @param position Centre de la tour en coordonnees pixel
    static std::unique_ptr<Tower> create(TowerType type, Vec2 position);

    /// @brief Cout de construction associe a un type (consultable sans instance)
    /// @param type Type dont on veut le cout
    static int cost_of(TowerType type);

    /// @brief Niveau maximum d'amelioration atteignable
    static constexpr int MAX_UPGRADE_LEVEL = 3;

    /// @brief Vrai si la tour peut encore etre amelioree
    bool can_upgrade() const;

    /// @brief Niveau d'amelioration courant (0 a MAX_UPGRADE_LEVEL)
    int upgrade_level() const;

    /// @brief Cout du prochain upgrade ; 0 si deja au niveau max
    int upgrade_cost() const;

    /// @brief Applique un niveau d'amelioration : stats multipliees, niveau++
    ///        Ne fait rien si la tour est deja au niveau max.
    void upgrade();

    /// @brief Snapshot des stats courantes (apres tous les upgrades appliques)
    TowerStats stats() const;

    /// @brief Stats qu'aurait la tour apres un upgrade supplementaire.
    ///         Pas d'operation safe: retourne stats() si deja au niveau max,
    ///         pas d'assert pour rester appelable sans pre-condition.
    TowerStats next_level_stats() const;

    /// @brief Stats de base d'un type sans instance prealable
    ///         (miroir de cost_of, utilise par la preview avant placement)
    static TowerStats base_stats_of(TowerType type);

protected:
    TowerType type_;
    Vec2 position_;
    float range_;
    float damage_;
    float attack_speed_;      ///< tirs par seconde
    float rotation_speed_;    ///< radians par seconde
    float projectile_speed_;  ///< px/s, servira a l'etape Projectile
    int cost_;
    int upgrade_level_ = 0;

    float attack_cooldown_ = 0.0f;  ///< secondes restantes avant le prochain tir
    float current_angle_ = 0.0f;    ///< orientation courante en radians

    std::shared_ptr<Texture> sprite_;   ///< nullable: fallback rectangle si nul
    std::shared_ptr<Font>    font_;     ///< nullable: pas de label Niv si nul


    // multiplicateurs appliques a chaque upgrade
    static constexpr float UPGRADE_DAMAGE_MULT       = 1.25f;
    static constexpr float UPGRADE_RANGE_MULT        = 1.15f;
    static constexpr float UPGRADE_ATTACK_SPEED_MULT = 1.10f;
};

/// @brief Tour equilibree, stats de reference
class Basic : public Tower {
public:
    explicit Basic(Vec2 position);
};

/// @brief Tour longue portee, cadence faible, gros degats
class Sniper : public Tower {
public:
    explicit Sniper(Vec2 position);
};

/// @brief Tour portee courte, gros degats
class Cannon : public Tower {
public:
    explicit Cannon(Vec2 position);
};

/// @brief Tour qui ralentit les ennemis via un SlowProjectile
class Freezing : public Tower {
public:
    explicit Freezing(Vec2 position);
    std::unique_ptr<Projectile> emit_projectile(Enemy* target) const override;
};

/// @brief Tour qui ne cible que les ennemis volants
class Antiair : public Tower {
public:
    explicit Antiair(Vec2 position);
    bool can_target(const Enemy& enemy) const override;
};

#endif
