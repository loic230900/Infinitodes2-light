#include "Game.hpp"
#include "Texture.hpp"
#include "Font.hpp"
#include <chrono>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <utility>
#include <SDL2/SDL.h>

Game::Game(std::vector<std::string> level_paths)
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , hud_(FONT_PATH)
    , textures_()
    , level_paths_(std::move(level_paths))
{
    assert(!level_paths_.empty() && "Game necessite au moins un niveau");

    tower_label_font_ = std::make_shared<Font>(FONT_PATH, TOWER_LABEL_FONT_SIZE);
    load_sprites();                               // sprites charges avant bind()
    hud_.bind(*this, WINDOW_WIDTH, WINDOW_HEIGHT); // bind() voit les sprites pour les icones
    restart(0);

    std::cout << " Infinitode 2 " << std::endl;
    std::cout << "Carte : " << level_paths_[current_level_] << " ("
              << map_->width() << "x" << map_->height() << ", "
              << map_->tower_spots().size() << " emplacements tour)" << std::endl;
    std::cout << "FLECHES       : selection emplacement de tour" << std::endl;
    std::cout << "1-5           : poser Basic / Sniper / Cannon / Freezing / Antiair" << std::endl;
    std::cout << "6-8           : modificateur Degats / Portee / Cadence (clic sur la carte)" << std::endl;
    std::cout << "ENTREE        : lancer la vague / sauter le delai" << std::endl;
    std::cout << "ESPACE        : play / pause" << std::endl;
    std::cout << "R / N         : rejouer / niveau suivant (ecran de fin)" << std::endl;
    std::cout << "ECHAP         : quitter" << std::endl;
    std::cout << "Argent: " << money_ << "  Vies: " << lives_ << std::endl;
}

void Game::run() {
    static constexpr float TARGET_FPS = 60.0f;
    static constexpr float TARGET_FRAME_TIME = 1.0f / TARGET_FPS;

    auto last_time = std::chrono::steady_clock::now();

    while (running_) {
        auto frame_start = std::chrono::steady_clock::now();
        float delta = std::chrono::duration<float>(frame_start - last_time).count();
        last_time = frame_start;

        handle_input();
        update(delta);
        render();

        auto frame_end = std::chrono::steady_clock::now();
        float frame_duration = std::chrono::duration<float>(frame_end - frame_start).count();
        if (frame_duration < TARGET_FRAME_TIME) {
            auto sleep_ms = static_cast<Uint32>((TARGET_FRAME_TIME - frame_duration) * 1000.0f);
            SDL_Delay(sleep_ms);
        }
    }
}

void Game::handle_input() {
    input_.poll();
    if (input_.quit_requested()) {
        running_ = false;
        return;
    }

    // ecran de fin: seule la HUD (rejouer / niveau suivant) et R/N au clavier
    if (state_ != GameState::Playing) {
        if (input_.mouse_clicked()) {
            hud_.handle_click(input_.mouse_position(), *this);
        }
        if (input_.pressed(SDL_SCANCODE_R)) try_restart_current();
        if (input_.pressed(SDL_SCANCODE_N)) try_load_next_level();
        return;
    }

    // navigation entre spots
    const std::size_t spot_count = map_->tower_spots().size();
    if (spot_count > 0) {
        if (input_.pressed(SDL_SCANCODE_RIGHT) || input_.pressed(SDL_SCANCODE_DOWN)) {
            selected_spot_ = (selected_spot_ + 1) % spot_count;
        }
        if (input_.pressed(SDL_SCANCODE_LEFT) || input_.pressed(SDL_SCANCODE_UP)) {
            selected_spot_ = (selected_spot_ + spot_count - 1) % spot_count;
        }
    }

    if (input_.mouse_clicked()) {
        const Vec2 mouse = input_.mouse_position();
        if (!hud_.handle_click(mouse, *this)) {
            if (placing_modifier_.has_value()) {
                try_place_modifier_at(mouse);
            } else {
                select_spot_at(mouse);
            }
        }
    }
    if (input_.mouse_right_clicked()) {
        cancel_placing_modifier();
    }

    if (input_.pressed(SDL_SCANCODE_1)) try_place_tower(TowerType::Basic);
    if (input_.pressed(SDL_SCANCODE_2)) try_place_tower(TowerType::Sniper);
    if (input_.pressed(SDL_SCANCODE_3)) try_place_tower(TowerType::Cannon);
    if (input_.pressed(SDL_SCANCODE_4)) try_place_tower(TowerType::Freezing);
    if (input_.pressed(SDL_SCANCODE_5)) try_place_tower(TowerType::Antiair);

    if (input_.pressed(SDL_SCANCODE_6)) try_start_placing_modifier(ModifierType::Damage);
    if (input_.pressed(SDL_SCANCODE_7)) try_start_placing_modifier(ModifierType::Range);
    if (input_.pressed(SDL_SCANCODE_8)) try_start_placing_modifier(ModifierType::AttackSpeed);

    if (input_.pressed(SDL_SCANCODE_U)) try_upgrade_tower();

    if (input_.pressed(SDL_SCANCODE_SPACE)) {
        paused_ = !paused_;
        hud_.push_notification(paused_ ? "Pause" : "Reprise");
    }

    if (input_.pressed(SDL_SCANCODE_RETURN)) {
        wave_manager_->call_next_wave();
    }
}

const Tower* Game::tower_at_spot(std::size_t spot_index) const {
    const auto& spots = map_->tower_spots();
    if (spot_index >= spots.size()) return nullptr;
    const Vec2 pos = spots[spot_index];
    auto it = std::find_if(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    return (it == towers_.end()) ? nullptr : it->get();
}

void Game::try_place_tower(TowerType type) {
    const auto& spots = map_->tower_spots();
    if (selected_spot_ >= spots.size()) return;

    if (tower_at_spot(selected_spot_) != nullptr) {
        hud_.push_notification("Emplacement deja occupe");
        return;
    }

    const int cost = Tower::cost_of(type);
    if (money_ < cost) {
        hud_.push_notification("Pas assez d'argent (cout: " + std::to_string(cost)
                               + ", argent: " + std::to_string(money_) + ")");
        return;
    }

    const Vec2 pos = spots[selected_spot_];
    money_ -= cost;
    towers_.push_back(Tower::create(type, pos));

    auto it_sprite = tower_sprites_.find(type);
    if (it_sprite != tower_sprites_.end()) {
        towers_.back()->set_sprite(it_sprite->second);
    }
    towers_.back()->set_font(tower_label_font_);

    hud_.push_notification("Tour placee. Argent restant: " + std::to_string(money_));
}

void Game::try_upgrade_tower() {
    const auto& spots = map_->tower_spots();
    if (selected_spot_ >= spots.size()) return;
    const Vec2 pos = spots[selected_spot_];

    // tower_at_spot() retourne const Tower* : upgrade() est non-const, find_if inline.
    auto it = std::find_if(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    if (it == towers_.end()) {
        hud_.push_notification("Aucune tour sur cet emplacement");
        return;
    }

    Tower& tower = **it;
    if (!tower.can_upgrade()) {
        hud_.push_notification("Tour deja au niveau maximum");
        return;
    }

    const int cost = tower.upgrade_cost();
    if (money_ < cost) {
        hud_.push_notification("Pas assez d'argent (upgrade: " + std::to_string(cost)
                               + ", argent: " + std::to_string(money_) + ")");
        return;
    }

    money_ -= cost;
    tower.upgrade();
    hud_.push_notification("Tour amelioree niv." + std::to_string(tower.upgrade_level())
                           + ". Argent restant: " + std::to_string(money_));
}

void Game::try_restart_current() {
    hud_.push_notification("Redemarrage du niveau " + std::to_string(current_level_ + 1));
    restart(current_level_);
}

void Game::try_load_next_level() {
    if (!has_next_level()) {
        hud_.push_notification("Pas de niveau suivant");
        return;
    }
    hud_.push_notification("Chargement du niveau " + std::to_string(current_level_ + 2));
    restart(current_level_ + 1);
}

void Game::restart(std::size_t level_index) {
    assert(level_index < level_paths_.size());

    current_level_ = level_index;

    enemies_.clear();
    towers_.clear();
    projectiles_.clear();
    modifiers_.clear();
    placing_modifier_.reset();

    map_ = std::make_unique<Map>(level_paths_[level_index]);
    map_->set_sprites(grass_tile_, path_tile_, spot_tile_);
    wave_manager_ = std::make_unique<WaveManager>(
        static_cast<int>(map_->tower_spots().size()));

    money_         = STARTING_MONEY;
    lives_         = STARTING_LIVES;
    selected_spot_ = 0;
    paused_        = false;
    state_         = GameState::Playing;
}

void Game::update(float delta) {
    hud_.update(delta);
    if (paused_) return;
    if (state_ != GameState::Playing) return;   // freeze frame pendant l'ecran de fin

    if (enemies_.empty()) {
        wave_manager_->notify_map_clear();
    }

    wave_manager_->update(delta, enemies_, map_->paths());
    bind_enemy_sprites();

    for (auto& enemy : enemies_) {
        enemy->update(delta);
    }
    // passe 1 : recalcule les multiplicateurs modificateurs avant le tir
    for (auto& tower : towers_) {
        tower->refresh_modifiers(modifiers_);
    }
    // passe 2 : mise a jour (ciblage + tir avec stats effectives)
    for (auto& tower : towers_) {
        tower->update(delta, enemies_, projectiles_);
    }
    for (auto& projectile : projectiles_) {
        projectile->update(delta, enemies_);
    }

    // passe on_death: chaque ennemi mort cette frame declenche son effet
    // (Strong split, Heli aura, defaut no-op). spawn_out separe pour eviter
    // d'invalider les references de la boucle d'iteration sur enemies_.
    std::vector<std::unique_ptr<Enemy>> spawn_out;
    for (auto& enemy : enemies_) {
        if (!enemy->is_alive() && !enemy->has_reached_exit()) {
            enemy->on_death(enemies_, spawn_out);
        }
    }

    for (const auto& enemy : enemies_) {
        if (enemy->has_reached_exit()) {
            --lives_;
            std::cout << "Ennemi passe ! Vies: " << lives_ << std::endl;
        } else if (!enemy->is_alive()) {
            money_ += enemy->reward();
            std::cout << "Ennemi tue ! +" << enemy->reward()
                      << " argent: " << money_ << std::endl;
        }
    }

    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(),
            [](const auto& e) {
                return !e->is_alive() || e->has_reached_exit();
            }),
        enemies_.end()
    );

    // Integration des splits apres erase : vivants, epargnes par remove_if.
    // bind_enemy_sprites() leur attribue le sprite Regular sans frame-glitch.
    if (!spawn_out.empty()) {
        for (auto& s : spawn_out) {
            enemies_.push_back(std::move(s));
        }
        bind_enemy_sprites();
    }

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(),
            [](const auto& p) { return !p->is_alive(); }),
        projectiles_.end()
    );

    // transitions de fin de partie : state_, pas running_
    if (lives_ <= 0) {
        std::cout << " DEFAITE " << std::endl;
        state_ = GameState::Defeat;
    } else if (wave_manager_->all_waves_spawned() && enemies_.empty()) {
        std::cout << " VICTOIRE " << std::endl;
        state_ = GameState::Victory;
    }
}

void Game::select_spot_at(Vec2 mouse) {
    const float local_x = mouse.x;
    const float local_y = mouse.y - static_cast<float>(HUD::TOPBAR_H);
    if (local_x < 0.0f || local_y < 0.0f) return;
    if (local_x >= static_cast<float>(MAP_WIDTH))  return;
    if (local_y >= static_cast<float>(MAP_HEIGHT)) return;

    const auto& spots = map_->tower_spots();
    const float half  = map_->case_size() * 0.5f;
    for (std::size_t i = 0; i < spots.size(); ++i) {
        const Vec2 s = spots[i];
        if (std::abs(s.x - local_x) <= half && std::abs(s.y - local_y) <= half) {
            selected_spot_ = i;
            return;
        }
    }
}

// accesseurs
int  Game::money()               const { return money_; }
int  Game::lives()               const { return lives_; }
std::size_t Game::selected_spot_index() const { return selected_spot_; }
const Map&         Game::map()            const { return *map_; }
const WaveManager& Game::wave_manager()   const { return *wave_manager_; }
const std::vector<std::unique_ptr<Tower>>& Game::towers() const { return towers_; }
Game::GameState    Game::state()          const { return state_; }
bool               Game::has_next_level() const { return current_level_ + 1 < level_paths_.size(); }

const Texture* Game::tower_sprite(TowerType type) const {
    const auto it = tower_sprites_.find(type);
    return (it == tower_sprites_.end()) ? nullptr : it->second.get();
}

const Texture* Game::enemy_sprite(EnemyType type) const {
    const auto it = enemy_sprites_.find(type);
    return (it == enemy_sprites_.end()) ? nullptr : it->second.get();
}

void Game::render() {
    renderer_.clear();

    SDL_Rect game_viewport{0, HUD::TOPBAR_H, MAP_WIDTH, MAP_HEIGHT};
    SDL_RenderSetViewport(renderer_.get(), &game_viewport);

    map_->render(renderer_);

    const auto& spots = map_->tower_spots();
    if (selected_spot_ < spots.size()) {
        const int s = map_->case_size();
        const Vec2 pos = spots[selected_spot_];
        SDL_Rect rect = {
            static_cast<int>(pos.x) - s / 2,
            static_cast<int>(pos.y) - s / 2,
            s, s
        };
        SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer_.get(), 255, 255, 0, 100);
        SDL_RenderFillRect(renderer_.get(), &rect);
    }

    for (const auto& modifier : modifiers_) modifier->render(renderer_);

    // (#1 #2) apercu de placement : ghost carre + cercle de portee a la souris
    if (placing_modifier_.has_value()) {
        const Vec2 ms = input_.mouse_position();
        const Vec2 ml{ms.x, ms.y - static_cast<float>(HUD::TOPBAR_H)};
        if (ml.x >= 0.0f && ml.y >= 0.0f &&
            ml.x < static_cast<float>(MAP_WIDTH) &&
            ml.y < static_cast<float>(MAP_HEIGHT)) {
            Modifier::draw_ghost        (renderer_, ml, *placing_modifier_);
            Modifier::draw_radius_circle(renderer_, ml, *placing_modifier_);
        }
    }

    // (#3) cercle de portee au survol d'un modificateur pose
    {
        const Vec2  ms      = input_.mouse_position();
        const Vec2  ml{ms.x, ms.y - static_cast<float>(HUD::TOPBAR_H)};
        const float half_sq = static_cast<float>(Modifier::SIZE * Modifier::SIZE) / 4.0f;
        for (const auto& modifier : modifiers_) {
            if (modifier->position().distance_squared_to(ml) <= half_sq) {
                Modifier::draw_radius_circle(renderer_, modifier->position(), modifier->type());
                break;
            }
        }
    }

    for (const auto& tower      : towers_)      tower     ->render(renderer_);
    for (const auto& enemy      : enemies_)     enemy     ->render(renderer_);
    for (const auto& projectile : projectiles_) projectile->render(renderer_);

    SDL_RenderSetViewport(renderer_.get(), nullptr);
    hud_.render(renderer_, *this, input_.mouse_position());
    renderer_.present();
}

void Game::try_start_placing_modifier(ModifierType type) {
    const int cost = next_modifier_cost(type);
    if (money_ < cost) {
        hud_.push_notification("Pas assez d'argent (cout: " + std::to_string(cost)
                               + ", argent: " + std::to_string(money_) + ")");
        return;
    }
    placing_modifier_ = type;
    hud_.push_notification("Mode placement modificateur - clic-droit: annuler");
}

void Game::try_place_modifier_at(Vec2 screen_pos) {
    if (!placing_modifier_.has_value()) return;
    const ModifierType type = *placing_modifier_;
    placing_modifier_.reset();

    const float mx = screen_pos.x;
    const float my = screen_pos.y - static_cast<float>(HUD::TOPBAR_H);
    if (mx < 0.0f || my < 0.0f ||
        mx >= static_cast<float>(MAP_WIDTH) ||
        my >= static_cast<float>(MAP_HEIGHT)) return;

    const Vec2 pos{mx, my};

    // (#5) uniquement sur case herbe : chemin/spawn/exit/spot seraient confus
    const auto [row, col] = map_->pixel_to_grid(pos);
    if (map_->case_at(row, col) != CaseType::Empty) {
        hud_.push_notification("Case invalide : uniquement sur herbe");
        return;
    }

    // pas de doublon visuel dans un rayon SIZE px
    const float min_dist_sq = static_cast<float>(Modifier::SIZE * Modifier::SIZE);
    const bool duplicate = std::any_of(modifiers_.begin(), modifiers_.end(),
        [&pos, min_dist_sq](const std::unique_ptr<Modifier>& m) {
            return m->position().distance_squared_to(pos) < min_dist_sq;
        });
    if (duplicate) {
        hud_.push_notification("Modificateur deja present ici");
        return;
    }

    // (#6) cap de stacking : aucune tour dans RADIUS ne doit avoir
    // >= 2 modificateurs du meme type qui l'affectent
    constexpr int MAX_SAME_TYPE_PER_TOWER = 2;
    const float radius_sq = Modifier::RADIUS * Modifier::RADIUS;
    for (const auto& tower : towers_) {
        if (tower->position().distance_squared_to(pos) > radius_sq) continue;
        const int count = static_cast<int>(std::count_if(
            modifiers_.begin(), modifiers_.end(),
            [&tower, type](const std::unique_ptr<Modifier>& m) {
                return m->type() == type && m->affects(*tower);
            }));
        if (count >= MAX_SAME_TYPE_PER_TOWER) {
            hud_.push_notification("Cap atteint : max " + std::to_string(MAX_SAME_TYPE_PER_TOWER)
                                   + " boosts du meme type par tour");
            return;
        }
    }

    // (#7) cout progressif : N-ieme du meme type coute N * base
    const int cost = next_modifier_cost(type);
    if (money_ < cost) {
        hud_.push_notification("Pas assez d'argent");
        return;
    }

    money_ -= cost;
    modifiers_.push_back(Modifier::create(type, pos));
    hud_.push_notification("Modificateur place (" + std::to_string(cost)
                           + " $). Argent restant: " + std::to_string(money_));
}

void Game::cancel_placing_modifier() {
    if (placing_modifier_.has_value()) {
        placing_modifier_.reset();
        hud_.push_notification("Placement annule");
    }
}

std::optional<ModifierType> Game::placing_modifier() const { return placing_modifier_; }
const std::vector<std::unique_ptr<Modifier>>& Game::modifiers() const { return modifiers_; }

int Game::next_modifier_cost(ModifierType type) const {
    const int already = static_cast<int>(std::count_if(
        modifiers_.begin(), modifiers_.end(),
        [type](const std::unique_ptr<Modifier>& m) { return m->type() == type; }));
    return Modifier::cost_of(type) * (1 + already);
}

void Game::load_sprites() {
    tower_sprites_[TowerType::Basic]    = textures_.load(renderer_, "assets/sprites/tower_basic.png");
    tower_sprites_[TowerType::Sniper]   = textures_.load(renderer_, "assets/sprites/tower_sniper.png");
    tower_sprites_[TowerType::Cannon]   = textures_.load(renderer_, "assets/sprites/tower_cannon.png");
    tower_sprites_[TowerType::Freezing] = textures_.load(renderer_, "assets/sprites/tower_freezing.png");
    tower_sprites_[TowerType::Antiair]  = textures_.load(renderer_, "assets/sprites/tower_antiair.png");

    enemy_sprites_[EnemyType::Regular] = textures_.load(renderer_, "assets/sprites/enemy_regular.png");
    enemy_sprites_[EnemyType::Fast]    = textures_.load(renderer_, "assets/sprites/enemy_fast.png");
    enemy_sprites_[EnemyType::Strong]  = textures_.load(renderer_, "assets/sprites/enemy_strong.png");
    enemy_sprites_[EnemyType::Armored] = textures_.load(renderer_, "assets/sprites/enemy_armored.png");
    enemy_sprites_[EnemyType::Heli]    = textures_.load(renderer_, "assets/sprites/enemy_heli.png");
    enemy_sprites_[EnemyType::Jet]     = textures_.load(renderer_, "assets/sprites/enemy_jet.png");

    // tuiles de map : retenues pour re-binding a chaque restart() sur un nouveau Map
    grass_tile_ = textures_.load(renderer_, "assets/sprites/tile_grass.png");
    path_tile_  = textures_.load(renderer_, "assets/sprites/tile_path.png");
    spot_tile_  = textures_.load(renderer_, "assets/sprites/tile_spot.png");
}

void Game::bind_enemy_sprites() {
    for (auto& enemy : enemies_) {
        auto it = enemy_sprites_.find(enemy->type());
        if (it != enemy_sprites_.end()) {
            enemy->set_sprite(it->second);
        }
    }
}
