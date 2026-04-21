#ifndef WAVE_HPP
#define WAVE_HPP

#include "Enemy.hpp"
#include <vector>
#include <memory>
#include <random>

/// @brief Description d'un groupe d'ennemis dans une vague
struct SpawnEntry {
    EnemyType type;     ///< type d'ennemi a generer
    int count;          ///< nombre d'ennemis de ce type dans le groupe
    float interval;     ///< secondes entre chaque spawn (utilise pour la moyenne)
};

/// @brief Gere la progression des vagues et le spawn des ennemis.
///        Route chaque ennemi sur le path adapte a son type (volant vs terrestre).
class WaveManager {
public:
    /// @brief Constructeur avec mise a l'echelle selon la difficulte de la carte
    /// @param tower_spot_count Nombre d'emplacements de tour sur la carte
    explicit WaveManager(int tower_spot_count);

    /// @brief Non copiable
    WaveManager(const WaveManager&) = delete;
    WaveManager& operator=(const WaveManager&) = delete;

    /// @brief Game signale que tous les ennemis ont disparu de la carte
    void notify_map_clear();

    /// @brief Le joueur lance la vague (premiere) ou saute le countdown (suivantes)
    void call_next_wave();

    /// @brief Met a jour le countdown et le spawn des ennemis.
    /// @param delta  Temps ecoule en secondes
    /// @param paths  paths[0] = principal (terrestres), paths[1] (si present) = volants
    void update(float delta,
                std::vector<std::unique_ptr<Enemy>>& enemies,
                const std::vector<std::vector<Vec2>>& paths);

    bool spawning() const;
    bool counting_down() const;
    float time_until_next_wave() const;
    int current_wave_number() const;
    int total_waves() const;
    bool all_waves_spawned() const;

    /// @brief Choisit le path adequat pour un type d'ennemi donne.
    ///        Volants (Heli, Jet) -> paths[1] si disponible, sinon paths[0].
    ///        Terrestres -> toujours paths[0].
    /// @param type  Type de l'ennemi a router
    /// @param paths Paths de la carte (au moins un element)
    /// @return Reference vers le path a utiliser (duree de vie : celle de paths)
    static const std::vector<Vec2>& route_for(EnemyType type,
                                              const std::vector<std::vector<Vec2>>& paths);

private:
    void start_wave();

    /// @brief Construit la queue de spawn melangee pour la vague courante
    void build_spawn_queue();

    static std::unique_ptr<Enemy> create_enemy(EnemyType type,
                                               const std::vector<std::vector<Vec2>>& paths);
    void init_waves();

    static constexpr float COUNTDOWN_DURATION = 5.0f;
    static constexpr int   BASE_TOWER_SPOTS   = 4;

    int tower_spot_count_;
    std::vector<std::vector<SpawnEntry>> waves_;
    int current_wave_ = -1;

    std::vector<EnemyType> spawn_queue_; ///< ordre melange des types
    int spawn_index_ = 0;               ///< prochain ennemi a spawner
    float wave_interval_ = 1.0f;        ///< intervalle moyen entre spawns
    float spawn_timer_ = 0.0f;

    bool spawning_ = false;
    bool countdown_ = false;
    float countdown_timer_ = 0.0f;
    bool waiting_for_clear_ = false;
    bool finished_ = false;
    bool first_wave_ = true;

    std::mt19937 rng_;  ///< generateur pour le melange
};

#endif
