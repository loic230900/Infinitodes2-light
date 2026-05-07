#ifndef TOWER_HPP
#define TOWER_HPP

#include "Vec2.hpp"
#include "world/Enemy.hpp"
#include "render/Texture.hpp"
#include <array>
#include <vector>
#include <memory>

class Renderer;
class Projectile;
class Font;
class Modifier;

/// @brief Types de tours du jeu
enum class TowerType {
    Basic,
    Sniper,
    Cannon,
    Freezing,
    Antiair
};

/// @brief Stats observables d'une tour: exposees a la HUD pour l'affichage
///         courant, la preview upgrade, et la comparaison avant placement.
///         Agregat sans invariants.
struct TowerStats {
    float damage;
    float range;
    float attack_speed;     ///< tirs par seconde
    float projectile_speed; ///< px/s
};


/// @brief Classe de base pour toutes les tours : stats, ciblage, rotation, rendu
class Tower {
    // Projectile credite l'XP via grant_xp lors d'un kill (apply_impact).
    // TowerTestAccess est une backdoor uniquement utilisee par les tests doctest.
    friend class Projectile;
    friend struct TowerTestAccess;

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

    virtual ~Tower() = default;

    Tower(const Tower&) = delete;
    Tower& operator=(const Tower&) = delete;

    /// @brief Met a jour la rotation, le cooldown, et declenche le tir
    /// @param delta Temps ecoule depuis la derniere frame en secondes
    /// @param enemies Ennemis vivants presents sur la carte
    /// @param projectiles Liste des projectiles en vol
    virtual void update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                        std::vector<std::unique_ptr<Projectile>>& projectiles);

    /// @brief Dessine la tour et un indicateur d'orientation
    /// @param renderer Le renderer SDL
    virtual void render(Renderer& renderer) const;

    /// @brief Vrai si la tour est autorisee a cibler cet ennemi
    /// @param enemy Ennemi candidat
    virtual bool can_target(const Enemy& enemy) const;

    /// @brief Construit le projectile emis par cette tour vers une cible.
    ///        Non-const: passe this (mutable) au projectile pour que
    ///        apply_impact puisse crediter l'XP via grant_xp (non-const).
    /// @param target Ennemi cible observe
    virtual std::unique_ptr<Projectile> emit_projectile(Enemy* target);

    Vec2 position() const;
    TowerType type() const;
    float range() const;
    float damage() const;
    int cost() const;

    /// @brief Associe un sprite a la tour. Non-possessive.
    void set_sprite(std::shared_ptr<Texture> sprite);

    /// @brief Associe la police pour le label "Niv .X". Nullable.
    void set_font(std::shared_ptr<Font> font);

    /// @brief Dessine le cercle de portee effective (avec upgrades et
    ///        modificateurs adjacents) autour de la tour. Utilise par
    ///        PlayingScene au survol souris pour visualiser la zone d'action.
    void draw_range_circle(Renderer& renderer) const;

    /// @brief Fabrique une tour du type demande
    static std::unique_ptr<Tower> create(TowerType type, Vec2 position);

    /// @brief Cout de construction associe a un type (consultable sans instance)
    static int cost_of(TowerType type);

    /// @brief Niveau maximum d'amelioration atteignable par argent
    static constexpr int MAX_UPGRADE_LEVEL = 3;

    /// @brief Nombre de paliers XP ; seuils cumules dans XP_TIER_THRESHOLDS.
    ///        Public pour permettre a la HUD de tracer la barre de progression
    ///        sans dupliquer les seuils.
    static constexpr int MAX_TIER = 3;
    static constexpr std::array<int, MAX_TIER> XP_TIER_THRESHOLDS = {4, 7, 10};

    bool can_upgrade() const;
    int upgrade_level() const;
    int upgrade_cost() const;
    void upgrade();

    /// @brief Snapshot des stats courantes (apres tous les upgrades appliques, sans modificateurs)
    TowerStats stats() const;

    /// @brief Stats qu'aurait la tour apres un upgrade supplementaire (sans modificateurs).
    ///        No-op safe : retourne stats() si deja au niveau max.
    TowerStats next_level_stats() const;

    /// @brief Recalcule les multiplicateurs de modificateurs pour cette tour.
    ///        Doit etre appele en debut de frame, avant update().
    void refresh_modifiers(const std::vector<std::unique_ptr<Modifier>>& modifiers);

    /// @brief Stats effectives avec modificateurs appliques.
    TowerStats effective_stats() const;

    /// @brief Stats effectives apres un upgrade supplementaire (avec modificateurs).
    ///        No-op safe : retourne effective_stats() si deja au niveau max.
    TowerStats next_level_effective_stats() const;

    /// @brief Stats de base d'un type sans instance prealable
    static TowerStats base_stats_of(TowerType type);

    /// @brief Cumul d'XP gagne par cette tour (1 XP = 1 kill credite)
    int xp() const;

    /// @brief Tier courant : 0 a MAX_TIER selon les seuils franchis
    int current_tier() const;

    /// @brief Kills restants avant le prochain palier ; 0 si deja au max
    int xp_to_next_tier() const;

private:
    /// @brief Credite de l'XP a la tour et declenche apply_tier_bonus()
    ///        autant de fois que de seuils franchis par cet appel.
    ///        Reserve aux Projectiles (friend) qui creditent les kills,
    ///        et a TowerTestAccess pour les tests unitaires.
    /// @param amount Nombre de points d'XP (typiquement 1 par kill)
    void grant_xp(int amount);

protected:
    TowerType type_;
    Vec2 position_;
    float range_;
    float damage_;
    float attack_speed_;
    float rotation_speed_;
    float projectile_speed_;
    int cost_;
    int upgrade_level_ = 0;
    int xp_            = 0;

    float attack_cooldown_ = 0.0f;
    float current_angle_   = 0.0f;

    // multiplicateurs appliques par les modificateurs adjacents; remis a 1.0 a chaque refresh
    float mod_damage_mult_       = 1.0f;
    float mod_range_mult_        = 1.0f;
    float mod_attack_speed_mult_ = 1.0f;

    std::shared_ptr<Texture> sprite_;
    std::shared_ptr<Font>    font_;

    // Cache du label "Niv .X": reconstruit uniquement quand upgrade_level_ change.
    mutable SDLTexturePtr label_texture_;
    mutable int label_cached_level_ = -1;
    mutable int label_cached_w_ = 0;
    mutable int label_cached_h_ = 0;

    // multiplicateurs appliques a chaque upgrade argent
    static constexpr float UPGRADE_DAMAGE_MULT       = 1.25f;
    static constexpr float UPGRADE_RANGE_MULT        = 1.15f;
    static constexpr float UPGRADE_ATTACK_SPEED_MULT = 1.10f;

    /// @brief Bonus applique au passage d'un tier XP.
    ///        La base applique un boost generique (damage *1.10, range *1.05).
    ///        Les derivees chainenttower::apply_tier_bonus puis ajoutent leur
    ///        specialisation comportementale.
    /// @param tier Numero du tier nouvellement atteint (1..MAX_TIER)
    virtual void apply_tier_bonus(int tier);
};

/// @brief Tour equilibree, stats de reference, pas de specialisation XP
class Basic : public Tower {
public:
    explicit Basic(Vec2 position);
protected:
    void apply_tier_bonus(int tier) override;
};

/// @brief Tour longue portee, cadence faible, gros degats.
///        Tier XP : projectile penetrant (traverse 1/2/3 ennemis supp.)
class Sniper : public Tower {
public:
    explicit Sniper(Vec2 position);
    std::unique_ptr<Projectile> emit_projectile(Enemy* target) override;
protected:
    void apply_tier_bonus(int tier) override;
private:
    int penetration_ = 0;  ///< nb d'ennemis supp. traverses (0 = classique)
};

/// @brief Tour portee courte, gros degats.
///        Tier XP : splash AOE autour de la cible (rayon 30/50/70 px)
class Cannon : public Tower {
public:
    explicit Cannon(Vec2 position);
    std::unique_ptr<Projectile> emit_projectile(Enemy* target) override;
protected:
    void apply_tier_bonus(int tier) override;
private:
    float aoe_radius_ = 0.0f;  ///< rayon de splash (0 = pas d'AOE)
};

/// @brief Tour qui ralentit les ennemis.
///        Tier XP : slow_factor renforce a chaque palier
class Freezing : public Tower {
public:
    explicit Freezing(Vec2 position);
    bool can_target(const Enemy& enemy) const override;
    std::unique_ptr<Projectile> emit_projectile(Enemy* target) override;
protected:
    void apply_tier_bonus(int tier) override;
private:
    float slow_factor_   = 0.5f;
    float slow_duration_ = 2.0f;
};

/// @brief Tour qui ne cible que les ennemis volants.
///        Tier XP : multi-cible (2/3/4 cibles par cycle de tir)
class Antiair : public Tower {
public:
    explicit Antiair(Vec2 position);
    bool can_target(const Enemy& enemy) const override;
    void update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                std::vector<std::unique_ptr<Projectile>>& projectiles) override;
protected:
    void apply_tier_bonus(int tier) override;
private:
    int max_targets_ = 1;  ///< cibles tirees par cycle de cooldown
};

#endif
