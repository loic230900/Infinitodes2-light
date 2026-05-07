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

/// @brief Stats observables d'une tour : exposees a la HUD pour l'affichage
///        courant, la preview upgrade, et la comparaison avant placement.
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
    Tower(TowerType type, Vec2 position,
          float range, float damage, float attack_speed,
          float rotation_speed, float projectile_speed, int cost);

    virtual ~Tower() = default;

    Tower(const Tower&) = delete;
    Tower& operator=(const Tower&) = delete;

    /// @brief Met a jour la rotation, le cooldown, et declenche le tir.
    virtual void update(float delta, const std::vector<std::unique_ptr<Enemy>>& enemies,
                        std::vector<std::unique_ptr<Projectile>>& projectiles);

    virtual void render(Renderer& renderer) const;

    virtual bool can_target(const Enemy& enemy) const;

    /// @brief Non-const : passe `this` au projectile pour que apply_impact
    ///        puisse crediter l'XP via grant_xp.
    virtual std::unique_ptr<Projectile> emit_projectile(Enemy* target);

    Vec2 position() const;
    TowerType type() const;
    float range() const;
    float damage() const;
    int cost() const;

    void set_sprite(std::shared_ptr<Texture> sprite);

    /// @brief Police du label "Niv .X". Nullable.
    void set_font(std::shared_ptr<Font> font);

    /// @brief Cercle de portee effective (upgrades + modificateurs adjacents).
    ///        Utilise par PlayingScene au survol souris.
    void draw_range_circle(Renderer& renderer) const;

    static std::unique_ptr<Tower> create(TowerType type, Vec2 position);
    static int cost_of(TowerType type);

    static constexpr int MAX_UPGRADE_LEVEL = 3;

    /// @brief Public pour que la HUD trace la barre de progression sans
    ///        dupliquer les seuils.
    static constexpr int MAX_TIER = 3;
    static constexpr std::array<int, MAX_TIER> XP_TIER_THRESHOLDS = {4, 7, 10};

    bool can_upgrade() const;
    int upgrade_level() const;
    int upgrade_cost() const;
    void upgrade();

    /// @brief Stats apres tous les upgrades, sans modificateurs.
    TowerStats stats() const;

    /// @brief Stats apres un upgrade supplementaire, sans modificateurs.
    ///        Retourne stats() si deja au niveau max.
    TowerStats next_level_stats() const;

    /// @brief Recalcule les multiplicateurs de modificateurs adjacents.
    ///        Doit etre appele en debut de frame, avant update().
    void refresh_modifiers(const std::vector<std::unique_ptr<Modifier>>& modifiers);

    TowerStats effective_stats() const;

    /// @brief Retourne effective_stats() si deja au niveau max.
    TowerStats next_level_effective_stats() const;

    static TowerStats base_stats_of(TowerType type);

    int xp() const;
    int current_tier() const;
    int xp_to_next_tier() const;

private:
    /// @brief Credite l'XP et declenche apply_tier_bonus() autant de fois que
    ///        de seuils franchis. Reserve aux friends.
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
    int xp_ = 0;

    float attack_cooldown_ = 0.0f;
    float current_angle_ = 0.0f;

    // multiplicateurs appliques par les modificateurs adjacents; remis a 1.0 a chaque refresh
    float mod_damage_mult_ = 1.0f;
    float mod_range_mult_ = 1.0f;
    float mod_attack_speed_mult_ = 1.0f;

    std::shared_ptr<Texture> sprite_;
    std::shared_ptr<Font> font_;

    // Cache du label "Niv .X": reconstruit uniquement quand upgrade_level_ change.
    mutable SDLTexturePtr label_texture_;
    mutable int label_cached_level_ = -1;
    mutable int label_cached_w_ = 0;
    mutable int label_cached_h_ = 0;

    static constexpr int SPRITE_SIZE = 40;

    // multiplicateurs appliques a chaque upgrade argent
    static constexpr float UPGRADE_DAMAGE_MULT = 1.25f;
    static constexpr float UPGRADE_RANGE_MULT = 1.15f;
    static constexpr float UPGRADE_ATTACK_SPEED_MULT = 1.10f;

    // multiplicateurs appliques a chaque palier XP (boost generique)
    static constexpr float TIER_DAMAGE_MULT = 1.10f;
    static constexpr float TIER_RANGE_MULT = 1.05f;

    /// @brief Boost generique de base (damage *1.10, range *1.05).
    ///        Les derivees chainent Tower::apply_tier_bonus puis specialisent.
    virtual void apply_tier_bonus(int tier);

    /// @brief Tourne current_angle_ vers target_pos d'au plus rotation_speed_*delta.
    ///        Retourne true si la tour est alignee sur la cible apres ce pas.
    bool aim_at(Vec2 target_pos, float delta);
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
    float slow_factor_ = 0.5f;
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
