#ifndef WAVE_HPP
#define WAVE_HPP

#include "world/Enemy.hpp"
#include <memory>
#include <random>
#include <string>
#include <vector>

/// @brief Groupe d'ennemis dans une vague
struct SpawnEntry {
    EnemyType type;
    int count;
    float interval;     ///< secondes moyennes entre chaque spawn
};

/// @brief Progression des vagues et spawn des ennemis. Vagues lues depuis un
///        fichier ASCII, fallback en dur. Route chaque ennemi sur le path
///        adapte (volant vs terrestre).
class WaveManager {
public:
    /// @brief tower_spot_count pilote le facteur de scaling
    ///        (count * tower_spot_count / BASE_TOWER_SPOTS). Si waves_path est
    ///        vide ou illisible, retombe sur load_defaults().
    explicit WaveManager(int tower_spot_count, const std::string& waves_path = {});

    WaveManager(const WaveManager&) = delete;
    WaveManager& operator=(const WaveManager&) = delete;

    void notify_map_clear();

    /// @brief Lance la 1re vague ou saute le countdown des suivantes.
    void call_next_wave();

    /// @brief paths[0] = terrestre, paths[1] (si present) = aerien.
    void update(float delta,
                std::vector<std::unique_ptr<Enemy>>& enemies,
                const std::vector<std::vector<Vec2>>& paths);

    bool spawning() const;
    bool counting_down() const;
    float time_until_next_wave() const;
    int current_wave_number() const;
    int total_waves() const;
    bool all_waves_spawned() const;

    /// @brief Volants (Heli, Jet) -> paths[1] si disponible, sinon paths[0].
    ///        Terrestres -> toujours paths[0].
    static const std::vector<Vec2>& route_for(EnemyType type,
                                              const std::vector<std::vector<Vec2>>& paths);

private:
    void start_wave();
    void build_spawn_queue();

    static std::unique_ptr<Enemy> create_enemy(EnemyType type,
                                               const std::vector<std::vector<Vec2>>& paths);

    /// @brief Throw std::runtime_error en cas d'erreur (parse, type, absent).
    void load_from_file(const std::string& path, float scale);

    /// @brief Fallback hard-code utilise si le fichier est absent ou invalide.
    void load_defaults(float scale);

    static constexpr float COUNTDOWN_DURATION = 5.0f;
    static constexpr int BASE_TOWER_SPOTS = 4;

    int tower_spot_count_;
    std::vector<std::vector<SpawnEntry>> waves_;
    int current_wave_ = -1;

    std::vector<EnemyType> spawn_queue_; ///< ordre melange
    int spawn_index_ = 0;
    float wave_interval_ = 1.0f;
    float spawn_timer_ = 0.0f;

    bool spawning_ = false;
    bool countdown_ = false;
    float countdown_timer_ = 0.0f;
    bool waiting_for_clear_ = false;
    bool finished_ = false;
    bool first_wave_ = true;

    std::mt19937 rng_;
};

#endif
