#include "Game.hpp"
#include "Texture.hpp"
#include "Font.hpp"
#include <chrono>
#include <algorithm>
#include <iostream>
#include <SDL2/SDL.h>

Game::Game(const std::string& map_path)
    : window_("Infinitode 2 version devs amateurs", WINDOW_WIDTH, WINDOW_HEIGHT)
    , renderer_(window_)
    , input_()
    , map_(map_path)
    , wave_manager_(static_cast<int>(map_.tower_spots().size()))
    , hud_(FONT_PATH)
{
    hud_.bind(*this, WINDOW_WIDTH, WINDOW_HEIGHT);
    tower_label_font_ = std::make_shared<Font>(FONT_PATH, TOWER_LABEL_FONT_SIZE);
    load_sprites();

    std::cout << " Infinitode 2 " << std::endl;
    std::cout << "Carte : " << map_path << " ("
              << map_.width() << "x" << map_.height() << ", "
              << map_.tower_spots().size() << " emplacements tour)" << std::endl;
    std::cout << "FLECHES       : selection emplacement de tour" << std::endl;
    std::cout << "1-5           : poser Basic / Sniper / Cannon / Freezing / Antiair" << std::endl;
    std::cout << "ENTREE        : lancer la vague / sauter le delai" << std::endl;
    std::cout << "ESPACE        : play / pause" << std::endl;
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

    // navigation entre les spots: cycle
    const std::size_t spot_count = map_.tower_spots().size();
    if(spot_count > 0){
        if(input_.pressed(SDL_SCANCODE_RIGHT) || input_.pressed(SDL_SCANCODE_DOWN)){
            selected_spot_ = (selected_spot_ + 1) % spot_count;
        }
        if(input_.pressed(SDL_SCANCODE_LEFT) || input_.pressed(SDL_SCANCODE_UP)){
            selected_spot_ = (selected_spot_ + spot_count - 1) % spot_count;
        }
    }

    // clic souris: priorite aux boutons HUD, sinon selection de spot sur la map
    if (input_.mouse_clicked()) {
        const Vec2 mouse = input_.mouse_position();
        if (!hud_.handle_click(mouse, *this)) {
            select_spot_at(mouse);
        }
    }

    //placement par chiffres
    if (input_.pressed(SDL_SCANCODE_1)) try_place_tower(TowerType::Basic);
    if (input_.pressed(SDL_SCANCODE_2)) try_place_tower(TowerType::Sniper);
    if (input_.pressed(SDL_SCANCODE_3)) try_place_tower(TowerType::Cannon);
    if (input_.pressed(SDL_SCANCODE_4)) try_place_tower(TowerType::Freezing);
    if (input_.pressed(SDL_SCANCODE_5)) try_place_tower(TowerType::Antiair);

    // amelioration de la tour presente sur le spot
    if (input_.pressed(SDL_SCANCODE_U)) try_upgrade_tower();


    // play / pause
    if (input_.pressed(SDL_SCANCODE_SPACE)) {
        paused_ = !paused_;
        std::cout << (paused_ ? "Pause" : "Reprise") << std::endl;
    }


    // lancement de vague
    if (input_.pressed(SDL_SCANCODE_RETURN)) {
        wave_manager_.call_next_wave();
    }
}

void Game::try_place_tower(TowerType type) {
    const auto& spots = map_.tower_spots();
    if (selected_spot_ >= spots.size()) return;
    const Vec2 pos = spots[selected_spot_];

    // spot deja occupe: comparaison en distance au carre, tolerance 1 pixel
    const bool occupied = std::any_of(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    if (occupied) {
        std::cout << "Emplacement deja occupe" << std::endl;
        return;
    }

    const int cost = Tower::cost_of(type);
    if (money_ < cost) {
        std::cout << "Pas assez d'argent (cout: " << cost
                  << ", argent: " << money_ << ")" << std::endl;
        return;
    }

    money_ -= cost;
    towers_.push_back(Tower::create(type, pos));
    
    // associer le sprite correspondant au type (lookup enum -> shared_ptr<Texture>)
    auto it_sprite = tower_sprites_.find(type);
    if (it_sprite != tower_sprites_.end()) {
        towers_.back()->set_sprite(it_sprite->second);
    }
    // police partagee pour le label Niv .X (meme shared_ptr pour toutes les tours)
    towers_.back()->set_font(tower_label_font_);

    std::cout << "Tour placee. Argent restant: " << money_ << std::endl;
}


void Game::try_upgrade_tower() {
    const auto& spots = map_.tower_spots();
    if (selected_spot_ >= spots.size()) return;
    const Vec2 pos = spots[selected_spot_];

    // trouver la tour sur ce spot: comparaison en distance au carre
    auto it = std::find_if(towers_.begin(), towers_.end(),
        [&pos](const std::unique_ptr<Tower>& t) {
            return t->position().distance_squared_to(pos) < 1.0f;
        });
    if (it == towers_.end()) {
        std::cout << "Aucune tour sur cet emplacement" << std::endl;
        return;
    }

    Tower& tower = **it;
    if (!tower.can_upgrade()) {
        std::cout << "Tour deja au niveau maximum" << std::endl;
        return;
    }

    const int cost = tower.upgrade_cost();
    if (money_ < cost) {
        std::cout << "Pas assez d'argent (cout upgrade: " << cost
                  << ", argent: " << money_ << ")" << std::endl;
        return;
    }

    money_ -= cost;
    tower.upgrade();
    std::cout << "Tour amelioree niveau " << tower.upgrade_level()
              << ". Argent restant: " << money_ << std::endl;
}


void Game::update(float delta) {
    if (paused_) return;

    //si la carte est vide, prevenir le wave manager
    if (enemies_.empty()) {
        wave_manager_.notify_map_clear();
    }
    
    // spawn des ennemis
    wave_manager_.update(delta, enemies_, map_.path());

    bind_enemy_sprites();

    // deplacement des ennemis
    for (auto& enemy : enemies_) {
        enemy->update(delta);
    }

    // mise a jour des tours (ciblage, rotation, projectile prochaine etape)
    for (auto& tower : towers_) {
        tower->update(delta, enemies_, projectiles_);
    }

    // mise a jour des projectiles : homing et impacts
    for (auto& projectile : projectiles_) {
        projectile->update(delta, enemies_);
    }

    // categoriser les ennemis sortis / tues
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

    // retirer les ennemis morts ou sortis
    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(),
            [](const auto& e) {
                return !e->is_alive() || e->has_reached_exit();
            }),
        enemies_.end()
    );

    // retirer les projectiles morts (cible atteinte ou disparue)
    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(),
            [](const auto& p) { return !p->is_alive(); }),
        projectiles_.end()
    );

    // game over
    if (lives_ <= 0) {
        std::cout << " GAME OVER " << std::endl;
        running_ = false;
    }

    // victoire
    if (wave_manager_.all_waves_spawned() && enemies_.empty()) {
        std::cout << "VICTOIRE" << std::endl;
        running_ = false;
    }
}

void Game::select_spot_at(Vec2 mouse) {
    // mouse en coord. fenetre. Zone de jeu: (0, TOPBAR_H) en haut-gauche.
    // La HUD lit le panneau droit donc ici on est tombe SOUS la HUD, on projette.
    const float local_x = mouse.x;
    const float local_y = mouse.y - static_cast<float>(HUD::TOPBAR_H);
    if (local_x < 0.0f || local_y < 0.0f) return;
    if (local_x >= static_cast<float>(MAP_WIDTH))  return;
    if (local_y >= static_cast<float>(MAP_HEIGHT)) return;

    const auto& spots = map_.tower_spots();
    const float half  = map_.case_size() * 0.5f;
    for (std::size_t i = 0; i < spots.size(); ++i) {
        const Vec2 s = spots[i];
        if (std::abs(s.x - local_x) <= half && std::abs(s.y - local_y) <= half) {
            selected_spot_ = i;
            return;
        }
    }
}


//getters
int Game::money() const { return money_; }
int Game::lives() const { return lives_; }
std::size_t Game::selected_spot_index() const { return selected_spot_; }
const Map& Game::map() const { return map_; }
const WaveManager& Game::wave_manager() const { return wave_manager_; }
const std::vector<std::unique_ptr<Tower>>& Game::towers() const { return towers_; }


void Game::render() {
    renderer_.clear();

    // zone de jeu decalee sous le top bar, largeur reduite a gauche du side panel.
    // Map/Tower/Enemy/Projectile dessinent en coordonnees locales (0,0)..(MAP_W,MAP_H)
    // sans savoir que le HUD existe : le viewport SDL fait la translation pour eux.
    SDL_Rect game_viewport{0, HUD::TOPBAR_H, MAP_WIDTH, MAP_HEIGHT};
    SDL_RenderSetViewport(renderer_.get(), &game_viewport);

    map_.render(renderer_);

    // highlight du spot selectionne: rectangle jaune semi-transparent
    const auto& spots = map_.tower_spots();
    if (selected_spot_ < spots.size()) {
        const int s = map_.case_size();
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

    for (const auto& tower : towers_) {
        tower->render(renderer_);
    }

    for (const auto& enemy : enemies_) {
        enemy->render(renderer_);
    }

    // projectiles dessus : effet visuel transitoire
    for (const auto& projectile : projectiles_) {
        projectile->render(renderer_);
    }

    // retour au viewport plein pour que la HUD s'exprime en coordonnees fenetre
    SDL_RenderSetViewport(renderer_.get(), nullptr);
    hud_.render(renderer_, *this, input_.mouse_position());  // ajout du mouse pos
    renderer_.present();
}

void Game::load_sprites() {
    // chargement unique au demarrage: fail-fast si un asset manque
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

    // tuiles de la map: herbe, chemin, socle de spot.
    // Pas stockes dans Game: Map les retient via shared_ptr, le cache TextureManager
    // garde une co-possession jusqu'a la fin de partie.
    map_.set_sprites(
        textures_.load(renderer_, "assets/sprites/tile_grass.png"),
        textures_.load(renderer_, "assets/sprites/tile_path.png"),
        textures_.load(renderer_, "assets/sprites/tile_spot.png"));
}


void Game::bind_enemy_sprites() {
    // assignation idempotente: set_sprite ecrase, mais seul un ennemi sans
    // sprite declenche le lookup. Evite de stocker
    for (auto& enemy : enemies_) {
        auto it = enemy_sprites_.find(enemy->type());
        if (it != enemy_sprites_.end()) {
            enemy->set_sprite(it->second);
        }
    }
}