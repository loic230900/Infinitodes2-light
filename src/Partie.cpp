#include "Partie.hpp"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <utility>

Partie::Partie(std::vector<std::string> level_paths,
               int starting_money, int starting_lives)
    : starting_money_(starting_money)
    , starting_lives_(starting_lives)
    , level_paths_(std::move(level_paths))
{
    assert(!level_paths_.empty() && "Partie necessite au moins un niveau");
}

void Partie::set_level_loaded_hook (LevelLoadedHook  h) { level_loaded_hook_  = std::move(h); }
void Partie::set_enemy_added_hook  (EnemyAddedHook   h) { enemy_added_hook_   = std::move(h); }
void Partie::set_tower_added_hook  (TowerAddedHook   h) { tower_added_hook_   = std::move(h); }
void Partie::set_notification_hook (NotificationHook h) { notification_hook_  = std::move(h); }
void Partie::set_state_changed_hook(StateChangedHook h) { state_changed_hook_ = std::move(h); }

void Partie::set_state(State s) {
    if (state_ == s) return;
    state_ = s;
    if (state_changed_hook_) state_changed_hook_(s);
}

void Partie::start() { restart(0); }

void Partie::notify(const std::string& msg) const {
    if (notification_hook_) notification_hook_(msg);
}

void Partie::restart(std::size_t level_index) {
    assert(level_index < level_paths_.size());
    current_level_ = level_index;

    enemies_.clear();
    towers_.clear();
    projectiles_.clear();
    modifiers_.clear();
    placing_modifier_.reset();

    const std::string& map_path = level_paths_[level_index];
    map_ = std::make_unique<Map>(map_path);

    // Cherche un fichier de vagues specifique a la carte (map.txt -> map.waves),
    // sinon retombe sur le fichier global, sinon laisse WaveManager utiliser
    // ses defauts hard-codes.
    const auto dot = map_path.find_last_of('.');
    const std::string per_map_waves = (dot == std::string::npos)
        ? map_path + ".waves"
        : map_path.substr(0, dot) + ".waves";

    std::string waves_path;
    if (std::ifstream(per_map_waves)) {
        waves_path = per_map_waves;
    } else if (std::ifstream("assets/waves.txt")) {
        waves_path = "assets/waves.txt";
    }

    wave_manager_ = std::make_unique<WaveManager>(
        static_cast<int>(map_->tower_spots().size()),
        waves_path);

    money_         = starting_money_;
    lives_         = starting_lives_;
    selected_spot_ = 0;
    paused_        = false;
    set_state(State::Playing);

    if (level_loaded_hook_) level_loaded_hook_(*map_);
}

void Partie::rebind_enemies() {
    if (!enemy_added_hook_) return;
    for (auto& e : enemies_) enemy_added_hook_(*e);
}

void Partie::update(float delta) {
    if (paused_ || state_ != State::Playing) return;

    if (enemies_.empty()) {
        wave_manager_->notify_map_clear();
    }

    const std::size_t before_spawn = enemies_.size();
    wave_manager_->update(delta, enemies_, map_->paths());
    if (enemies_.size() != before_spawn) rebind_enemies();

    for (auto& e : enemies_) e->update(delta);

    // passe 1 : recalcul des multiplicateurs avant tir
    for (auto& t : towers_) t->refresh_modifiers(modifiers_);
    // passe 2 : ciblage + tir avec stats effectives
    for (auto& t : towers_) t->update(delta, enemies_, projectiles_);

    for (auto& p : projectiles_) p->update(delta, enemies_);

    // on_death : split eventuel collecte hors boucle pour ne pas invalider
    // les references de la boucle d'iteration
    std::vector<std::unique_ptr<Enemy>> spawn_out;
    for (auto& e : enemies_) {
        if (!e->is_alive() && !e->has_reached_exit()) {
            e->on_death(enemies_, spawn_out);
        }
    }

    for (const auto& e : enemies_) {
        if (e->has_reached_exit()) {
            --lives_;
            notify("Ennemi passe ! Vies: " + std::to_string(lives_));
        } else if (!e->is_alive()) {
            money_ += e->reward();
            notify("Ennemi tue ! +" + std::to_string(e->reward())
                   + ", argent: " + std::to_string(money_));
        }
    }

    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(),
            [](const auto& e) {
                return !e->is_alive() || e->has_reached_exit();
            }),
        enemies_.end()
    );

    if (!spawn_out.empty()) {
        for (auto& s : spawn_out) {
            if (enemy_added_hook_) enemy_added_hook_(*s);
            enemies_.push_back(std::move(s));
        }
    }

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(),
            [](const auto& p) { return !p->is_alive(); }),
        projectiles_.end()
    );

    if (lives_ <= 0) {
        set_state(State::Defeat);
        notify("DEFAITE");
    } else if (wave_manager_->all_waves_spawned() && enemies_.empty()) {
        set_state(State::Victory);
        notify("VICTOIRE");
    }
}

void Partie::try_place_tower(TowerType type) {
    if (state_ != State::Playing) return;
    const auto& spots = map_->tower_spots();
    if (selected_spot_ >= spots.size()) return;

    if (tower_at_spot(selected_spot_) != nullptr) {
        notify("Emplacement deja occupe");
        return;
    }

    const int cost = Tower::cost_of(type);
    if (money_ < cost) {
        notify("Pas assez d'argent (cout: " + std::to_string(cost)
               + ", argent: " + std::to_string(money_) + ")");
        return;
    }

    money_ -= cost;
    towers_.push_back(Tower::create(type, spots[selected_spot_]));
    if (tower_added_hook_) tower_added_hook_(*towers_.back());

    notify("Tour placee. Argent restant: " + std::to_string(money_));
}

void Partie::try_upgrade_tower() {
    if (state_ != State::Playing) return;
    const auto& spots = map_->tower_spots();
    if (selected_spot_ >= spots.size()) return;
    const Vec2 pos = spots[selected_spot_];

    auto it = std::find_if(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    if (it == towers_.end()) {
        notify("Aucune tour sur cet emplacement");
        return;
    }

    Tower& tower = **it;
    if (!tower.can_upgrade()) {
        notify("Tour deja au niveau maximum");
        return;
    }

    const int cost = tower.upgrade_cost();
    if (money_ < cost) {
        notify("Pas assez d'argent (upgrade: " + std::to_string(cost)
               + ", argent: " + std::to_string(money_) + ")");
        return;
    }

    money_ -= cost;
    tower.upgrade();
    notify("Tour amelioree niv." + std::to_string(tower.upgrade_level())
           + ". Argent restant: " + std::to_string(money_));
}

void Partie::try_start_placing_modifier(ModifierType type) {
    if (state_ != State::Playing) return;
    const int cost = next_modifier_cost(type);
    if (money_ < cost) {
        notify("Pas assez d'argent (cout: " + std::to_string(cost)
               + ", argent: " + std::to_string(money_) + ")");
        return;
    }
    placing_modifier_ = type;
    notify("Mode placement modificateur - clic-droit: annuler");
}

void Partie::try_place_modifier_at(Vec2 world_pos) {
    if (!placing_modifier_.has_value()) return;
    const ModifierType type = *placing_modifier_;
    placing_modifier_.reset();

    const auto [row, col] = map_->pixel_to_grid(world_pos);
    if (map_->case_at(row, col) != CaseType::Empty) {
        notify("Case invalide : uniquement sur herbe");
        return;
    }

    const float min_dist_sq = static_cast<float>(Modifier::SIZE * Modifier::SIZE);
    const bool duplicate = std::any_of(modifiers_.begin(), modifiers_.end(),
        [world_pos, min_dist_sq](const std::unique_ptr<Modifier>& m) {
            return m->position().distance_squared_to(world_pos) < min_dist_sq;
        });
    if (duplicate) {
        notify("Modificateur deja present ici");
        return;
    }

    constexpr int MAX_SAME_TYPE_PER_TOWER = 2;
    const float radius_sq = Modifier::RADIUS * Modifier::RADIUS;
    for (const auto& tower : towers_) {
        if (tower->position().distance_squared_to(world_pos) > radius_sq) continue;
        const int n = static_cast<int>(std::count_if(
            modifiers_.begin(), modifiers_.end(),
            [&tower, type](const std::unique_ptr<Modifier>& m) {
                return m->type() == type && m->affects(*tower);
            }));
        if (n >= MAX_SAME_TYPE_PER_TOWER) {
            notify("Cap atteint : max " + std::to_string(MAX_SAME_TYPE_PER_TOWER)
                   + " boosts du meme type par tour");
            return;
        }
    }

    const int cost = next_modifier_cost(type);
    if (money_ < cost) { notify("Pas assez d'argent"); return; }

    money_ -= cost;
    modifiers_.push_back(Modifier::create(type, world_pos));
    notify("Modificateur place (" + std::to_string(cost)
           + " $). Argent restant: " + std::to_string(money_));
}

void Partie::cancel_placing_modifier() {
    if (placing_modifier_.has_value()) {
        placing_modifier_.reset();
        notify("Placement annule");
    }
}

void Partie::try_restart_current() {
    notify("Redemarrage du niveau " + std::to_string(current_level_ + 1));
    restart(current_level_);
}

void Partie::try_load_next_level() {
    if (!has_next_level()) {
        notify("Pas de niveau suivant");
        return;
    }
    notify("Chargement du niveau " + std::to_string(current_level_ + 2));
    restart(current_level_ + 1);
}

void Partie::call_next_wave() { wave_manager_->call_next_wave(); }

void Partie::toggle_pause() {
    paused_ = !paused_;
    notify(paused_ ? "Pause" : "Reprise");
}

void Partie::select_next_spot() {
    const std::size_t n = map_->tower_spots().size();
    if (n > 0) selected_spot_ = (selected_spot_ + 1) % n;
}

void Partie::select_prev_spot() {
    const std::size_t n = map_->tower_spots().size();
    if (n > 0) selected_spot_ = (selected_spot_ + n - 1) % n;
}

void Partie::select_spot_at_world(Vec2 world_pos) {
    const auto& spots = map_->tower_spots();
    const float half  = map_->case_size() * 0.5f;
    for (std::size_t i = 0; i < spots.size(); ++i) {
        const Vec2 s = spots[i];
        if (std::abs(s.x - world_pos.x) <= half &&
            std::abs(s.y - world_pos.y) <= half) {
            selected_spot_ = i;
            return;
        }
    }
}

bool Partie::has_next_level() const {
    return current_level_ + 1 < level_paths_.size();
}

int Partie::next_modifier_cost(ModifierType type) const {
    const int already = static_cast<int>(std::count_if(
        modifiers_.begin(), modifiers_.end(),
        [type](const std::unique_ptr<Modifier>& m) { return m->type() == type; }));
    return Modifier::cost_of(type) * (1 + already);
}

const Tower* Partie::tower_at_spot(std::size_t spot_index) const {
    const auto& spots = map_->tower_spots();
    if (spot_index >= spots.size()) return nullptr;
    const Vec2 pos = spots[spot_index];
    auto it = std::find_if(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    return (it == towers_.end()) ? nullptr : it->get();
}
