#ifndef GAME_HPP
#define GAME_HPP

#include "Window.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Map.hpp"
#include "Enemy.hpp"
#include "Wave.hpp"
#include "Tower.hpp"
#include "Projectile.hpp"
#include "Modifier.hpp"
#include "HUD.hpp"
#include "TextureManager.hpp"
#include "Font.hpp"
#include <vector>
#include <memory>
#include <optional>
#include <string>
#include <cstddef>
#include <unordered_map>

/// @brief Classe principale: possede tous les systemes, execute la boucle de jeu
class Game {
public:
    /// @brief Phase de jeu courante : pilote la machine a etats fin-de-partie.
    ///        Playing : gameplay normal. Victory/Defeat : ecran de fin actif,
    ///        la boucle tourne toujours mais update() et gameplay sont geles.
    enum class GameState { Playing, Victory, Defeat };

    /// @brief Cree le jeu avec une liste ordonnee de niveaux.
    ///        Le premier est charge immediatement ; les suivants sont atteints
    ///        via le bouton "Niveau suivant" en fin de partie.
    /// @param level_paths Au moins un chemin vers un fichier de carte ASCII
    explicit Game(std::vector<std::string> level_paths);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void run();

    // accesseurs d'observation (const-correct, non-proprietaires)
    int money() const;
    int lives() const;
    std::size_t selected_spot_index() const;
    const Map& map() const;
    const WaveManager& wave_manager() const;
    const std::vector<std::unique_ptr<Tower>>& towers() const;

    /// @brief Retourne la tour posee sur le spot d'index donne, ou nullptr.
    ///        Non-proprietaire. Centralise la recherche par position spot.
    const Tower* tower_at_spot(std::size_t spot_index) const;

    /// @brief Phase de jeu : observee par la HUD pour commuter rendu et clics
    GameState state() const;

    /// @brief Sprite cache pour un type de tour. Non-proprietaire : la
    ///        duree de vie est garantie par tower_sprites_ (shared_ptr).
    ///        Retourne nullptr si le type est absent du cache.
    const Texture* tower_sprite(TowerType type) const;

    /// @brief Sprite cache pour un type d'ennemi. Voir tower_sprite().
    ///        Retourne nullptr si le type est absent du cache.
    const Texture* enemy_sprite(EnemyType type) const;

    /// @brief Vrai si un niveau succede au niveau courant dans la liste fournie au ctor
    bool has_next_level() const;

    /// @brief Actions joueur (public : declenchables depuis clavier ou HUD)
    void try_place_tower(TowerType type);
    void try_upgrade_tower();

    /// @brief Entre en mode placement de modificateur (argent verifie mais pas debite).
    ///        No-operation si pas assez d'argent.
    void try_start_placing_modifier(ModifierType type);

    /// @brief Place le modificateur courant aux coordonnees ecran donnees.
    ///        Quitte le mode placement dans tous les cas (valide ou non).
    void try_place_modifier_at(Vec2 screen_pos);

    /// @brief Annule le mode placement de modificateur.
    void cancel_placing_modifier();

    /// @brief Type de modificateur en cours de placement, vide sinon.
    std::optional<ModifierType> placing_modifier() const;

    /// @brief Liste des modificateurs poses sur la carte.
    const std::vector<std::unique_ptr<Modifier>>& modifiers() const;

    /// @brief Cout du prochain modificateur du type donne.
    ///        Formule : cost_of(type) * (1 + nb_deja_poses_de_ce_type).
    int next_modifier_cost(ModifierType type) const;

    /// @brief Recharge le niveau courant from scratch (argent, vies, entites)
    void try_restart_current();

    /// @brief Charge le niveau suivant ; no-op si has_next_level() == false
    void try_load_next_level();

private:
    void handle_input();
    void update(float delta);
    void render();

    void select_spot_at(Vec2 mouse);

    /// @brief Reinitialise totalement l'etat de partie sur un index de niveau donne.
    ///        Vide enemies/towers/projectiles, recree map_ et wave_manager_,
    ///        rebind les sprites de tuiles, remet argent/vies/selected_spot/state_.
    /// @param level_index Doit etre valide (assert); la validation  est
    ///                    faite par try_load_next_level / try_restart_current.
    void restart(std::size_t level_index);

    void load_sprites();
    void bind_enemy_sprites();

    // dimensions
    static constexpr int MAP_WIDTH     = 800;
    static constexpr int MAP_HEIGHT    = 600;
    static constexpr int WINDOW_WIDTH  = MAP_WIDTH  + HUD::SIDEBAR_W;
    static constexpr int WINDOW_HEIGHT = MAP_HEIGHT + HUD::TOPBAR_H + HUD::BOTTOMBAR_H;

    static constexpr int STARTING_MONEY = 350;
    static constexpr int STARTING_LIVES = 30;
    static constexpr const char* FONT_PATH             = "assets/fonts/DejaVuSans.ttf";
    static constexpr int         TOWER_LABEL_FONT_SIZE = 10;

    Window       window_;
    Renderer     renderer_;
    InputHandler input_;
    HUD          hud_;
    TextureManager               textures_;
    std::shared_ptr<Font>        tower_label_font_;

    // pilotees dynamiquement: reconstruites a chaque restart
    std::unique_ptr<Map>         map_;
    std::unique_ptr<WaveManager> wave_manager_;

    std::vector<std::string> level_paths_;
    std::size_t              current_level_ = 0;

    std::vector<std::unique_ptr<Enemy>>      enemies_;
    std::vector<std::unique_ptr<Tower>>      towers_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;
    std::vector<std::unique_ptr<Modifier>>   modifiers_;
    std::optional<ModifierType>              placing_modifier_;
    std::unordered_map<TowerType, std::shared_ptr<Texture>> tower_sprites_;
    std::unordered_map<EnemyType, std::shared_ptr<Texture>> enemy_sprites_;

    // tuiles de map retenues au niveau Game: re-binding Map a chaque restart()
    std::shared_ptr<Texture> grass_tile_;
    std::shared_ptr<Texture> path_tile_;
    std::shared_ptr<Texture> spot_tile_;

    std::size_t selected_spot_ = 0;
    int         money_         = STARTING_MONEY;
    int         lives_         = STARTING_LIVES;
    bool        paused_        = false;
    bool        running_       = true;     ///< boucle run() ; quit SDL uniquement
    GameState   state_         = GameState::Playing;
};

#endif
