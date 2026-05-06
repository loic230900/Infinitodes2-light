#include "world/Wave.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

WaveManager::WaveManager(int tower_spot_count, const std::string& waves_path)
    : tower_spot_count_(tower_spot_count)
    , rng_(std::random_device{}())
{
    const float scale = static_cast<float>(tower_spot_count_) / BASE_TOWER_SPOTS;
    std::cout << "Difficulte : " << tower_spot_count_
              << " emplacements, facteur x" << scale << std::endl;

    if (waves_path.empty()) {
        load_defaults(scale);
        return;
    }

    try {
        load_from_file(waves_path, scale);
        std::cout << "Vagues chargees depuis " << waves_path
                  << " (" << waves_.size() << " vagues)" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Vagues : " << e.what()
                  << ", fallback sur les vagues par defaut" << std::endl;
        waves_.clear();
        load_defaults(scale);
    }
}

namespace {
    EnemyType parse_type(const std::string& s) {
        if (s == "Regular") return EnemyType::Regular;
        if (s == "Fast")    return EnemyType::Fast;
        if (s == "Strong")  return EnemyType::Strong;
        if (s == "Armored") return EnemyType::Armored;
        if (s == "Heli")    return EnemyType::Heli;
        if (s == "Jet")     return EnemyType::Jet;
        throw std::runtime_error("type d'ennemi inconnu : " + s);
    }

    bool is_blank(const std::string& s) {
        return std::all_of(s.begin(), s.end(), [](char c) {
            return std::isspace(static_cast<unsigned char>(c));
        });
    }
}

void WaveManager::load_from_file(const std::string& path, float scale) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("fichier introuvable : " + path);

    auto scaled = [scale](int n) {
        return std::max(1, static_cast<int>(n * scale + 0.5f));
    };

    std::string line;
    int line_no = 0;
    while (std::getline(f, line)) {
        ++line_no;

        // Commentaire en milieu de ligne: tout ce qui suit '#' est ignore.
        const auto h = line.find('#');
        if (h != std::string::npos) line.erase(h);

        if (is_blank(line)) continue;

        std::vector<SpawnEntry> wave;
        std::istringstream iss(line);
        std::string token;
        while (iss >> token) {
            // token attendu : Type:count:interval
            const auto p1 = token.find(':');
            const auto p2 = (p1 == std::string::npos)
                            ? std::string::npos
                            : token.find(':', p1 + 1);
            if (p1 == std::string::npos || p2 == std::string::npos) {
                throw std::runtime_error(
                    "ligne " + std::to_string(line_no)
                    + " : token mal forme '" + token + "' (attendu Type:count:interval)");
            }
            const std::string ty_str  = token.substr(0, p1);
            const std::string cnt_str = token.substr(p1 + 1, p2 - p1 - 1);
            const std::string itv_str = token.substr(p2 + 1);

            try {
                const int   count    = std::stoi(cnt_str);
                const float interval = std::stof(itv_str);
                if (count <= 0 || interval <= 0.0f) {
                    throw std::runtime_error("count/interval doivent etre > 0");
                }
                wave.push_back({parse_type(ty_str), scaled(count), interval});
            } catch (const std::invalid_argument&) {
                throw std::runtime_error(
                    "ligne " + std::to_string(line_no)
                    + " : count ou interval non numerique dans '" + token + "'");
            }
        }
        if (!wave.empty()) waves_.push_back(std::move(wave));
    }
    if (waves_.empty()) throw std::runtime_error("aucune vague chargee depuis " + path);
}

void WaveManager::load_defaults(float scale) {
    auto scaled = [scale](int n) { return std::max(1, static_cast<int>(n * scale + 0.5f)); };

    // vague 1
    waves_.push_back({
        {EnemyType::Regular, scaled(5), 1.5f}
    });
    // vague 2
    waves_.push_back({
        {EnemyType::Regular, scaled(8), 1.2f},
        {EnemyType::Fast,    scaled(3), 1.0f}
    });
    // vague 3
    waves_.push_back({
        {EnemyType::Regular, scaled(5), 1.0f},
        {EnemyType::Fast,    scaled(5), 0.8f},
        {EnemyType::Strong,  scaled(2), 1.5f},
        {EnemyType::Heli,    scaled(1), 1.2f}
    });
    // vague 4 : Strong reduit, chaque mort genere 2 Regular au split
    waves_.push_back({
        {EnemyType::Fast,    scaled(3), 0.8f},
        {EnemyType::Strong,  scaled(2), 1.2f},
        {EnemyType::Armored, scaled(5), 1.0f},
        {EnemyType::Heli,    scaled(2), 1.0f}
    });
    // vague 5
    waves_.push_back({
        {EnemyType::Armored, scaled(5), 0.8f},
        {EnemyType::Heli,    scaled(3), 1.0f},
        {EnemyType::Jet,     scaled(2), 0.7f}
    });
}

// construction de la queue melangee

void WaveManager::build_spawn_queue() {
    spawn_queue_.clear();

    const auto& wave = waves_[current_wave_];
    float total_time = 0.0f;
    int total_count = 0;

    for (const auto& group : wave) {
        for (int i = 0; i < group.count; ++i) {
            spawn_queue_.push_back(group.type);
        }
        total_time += group.count * group.interval;
        total_count += group.count;
    }

    wave_interval_ = (total_count > 0) ? total_time / total_count : 1.0f;

    std::shuffle(spawn_queue_.begin(), spawn_queue_.end(), rng_);
    spawn_index_ = 0;
}

// demarrage d'une vague

void WaveManager::start_wave() {
    ++current_wave_;
    spawn_timer_ = 0.0f;
    spawning_ = true;
    countdown_ = false;
    waiting_for_clear_ = false;
    first_wave_ = false;

    build_spawn_queue();

    std::cout << "Vague " << (current_wave_ + 1)
              << "/" << waves_.size() << " lancee" << std::endl;
}

// Game signale que la carte est vide

void WaveManager::notify_map_clear() {
    if (!waiting_for_clear_) return;

    if (current_wave_ + 1 >= static_cast<int>(waves_.size())) {
        finished_ = true;
        waiting_for_clear_ = false;
        std::cout << "Derniere vague terminee" << std::endl;
        return;
    }

    waiting_for_clear_ = false;
    countdown_ = true;
    countdown_timer_ = COUNTDOWN_DURATION;
    std::cout << "Prochaine vague dans " << COUNTDOWN_DURATION
              << "s - ENTREE pour lancer" << std::endl;
}

// le joueur appuie sur Entree

void WaveManager::call_next_wave() {
    if (first_wave_) {
        start_wave();
        return;
    }
    if (!countdown_) return;
    start_wave();
}

// routage: choisit le path selon le type d'ennemi

const std::vector<Vec2>& WaveManager::route_for(EnemyType type,
                                                 const std::vector<std::vector<Vec2>>& paths) {
    // Volants (Heli, Jet) empruntent paths[1] si la carte en declare un.
    // Duplication intentionnelle avec les ctors Heli/Jet: 2 valeurs stables,
    // ajouter un nouvel ennemi volant implique de mettre a jour ici aussi.
    const bool flying = (type == EnemyType::Heli || type == EnemyType::Jet);
    if (flying && paths.size() >= 2) return paths[1];
    return paths[0];
}

// mise a jour

void WaveManager::update(float delta,
                         std::vector<std::unique_ptr<Enemy>>& enemies,
                         const std::vector<std::vector<Vec2>>& paths) {
    if (finished_) return;

    if (countdown_) {
        countdown_timer_ -= delta;
        if (countdown_timer_ <= 0.0f) {
            start_wave();
        } else {
            return;
        }
    }

    if (first_wave_) return;
    if (waiting_for_clear_) return;
    if (!spawning_) return;

    spawn_timer_ -= delta;
    if (spawn_timer_ > 0.0f) return;

    enemies.push_back(create_enemy(spawn_queue_[spawn_index_], paths));
    ++spawn_index_;
    spawn_timer_ = wave_interval_;

    if (spawn_index_ >= static_cast<int>(spawn_queue_.size())) {
        spawning_ = false;
        waiting_for_clear_ = true;
    }
}

std::unique_ptr<Enemy> WaveManager::create_enemy(EnemyType type,
                                                  const std::vector<std::vector<Vec2>>& paths) {
    const auto& path = route_for(type, paths);
    switch (type) {
        case EnemyType::Regular: return std::make_unique<Regular>(path);
        case EnemyType::Fast:    return std::make_unique<Fast>(path);
        case EnemyType::Strong:  return std::make_unique<Strong>(path);
        case EnemyType::Armored: return std::make_unique<Armored>(path);
        case EnemyType::Heli:    return std::make_unique<Heli>(path);
        case EnemyType::Jet:     return std::make_unique<Jet>(path);
    }
    return std::make_unique<Regular>(path);
}

// accesseurs

bool WaveManager::spawning() const { return spawning_; }
bool WaveManager::counting_down() const { return countdown_; }

float WaveManager::time_until_next_wave() const {
    return countdown_ ? countdown_timer_ : 0.0f;
}

int WaveManager::current_wave_number() const { return current_wave_ + 1; }
int WaveManager::total_waves() const { return static_cast<int>(waves_.size()); }
bool WaveManager::all_waves_spawned() const { return finished_; }
