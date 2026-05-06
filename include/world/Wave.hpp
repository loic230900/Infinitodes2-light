#ifndef WAVE_HPP
#define WAVE_HPP

#include "world/Enemy.hpp"
#include <memory>
#include <random>
#include <string>
#include <vector>

/// @brief Description d'un groupe d'ennemis dans une vague
struct SpawnEntry {
    EnemyType type;     ///< type d'ennemi a generer
    int count;          ///< nombre d'ennemis de ce type dans le groupe
    float interval;     ///< secondes entre chaque spawn (utilise pour la moyenne)
};

/// @brief Gere la progression des vagues et le spawn des ennemis.
///        Vagues lues depuis un fichier ASCII, fallback sur des defauts en dur.
///        Route chaque ennemi sur le path adapte a son type (volant vs terrestre).
class WaveManager {
public:
    /// @brief Constructeur avec mise a l'echelle selon la difficulte.
    /// @param tower_spot_count Nombre d'emplacements de tour sur la carte. Pilote
    ///                         le facteur de scaling (count * tower_spot_count / BASE_TOWER_SPOTS).
    /// @param waves_path       Fichier ASCII des vagues. Si vide ou illisible,
    ///                         retombe sur load_defaults().
    explicit WaveManager(int tower_spot_count, const std::string& waves_path = {});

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
    static const std::vector<Vec2>& route_for(EnemyType type,
                                              const std::vector<std::vector<Vec2>>& paths);

private:
    void start_wave();
    void build_spawn_queue();

    static std::unique_ptr<Enemy> create_enemy(EnemyType type,
                                               const std::vector<std::vector<Vec2>>& paths);

    /// @brief Lit waves_ depuis un fichier au format documente.
    ///        Throw std::runtime_error en cas d'erreur (parse, type inconnu, fichier absent).
    void load_from_file(const std::string& path, float scale);

    /// @brief Construit waves_ avec les valeurs par defaut hard-codees.
    ///        Conserve comme fallback si le fichier est absent ou invalide.
    void load_defaults(float scale);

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
