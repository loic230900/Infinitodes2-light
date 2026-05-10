#ifndef MAP_HPP
#define MAP_HPP

#include "Vec2.hpp"
#include <vector>
#include <string>
#include <utility>
#include <memory>

class Renderer;
class Texture;

/// @brief Types de cases de la carte
enum class CaseType {
    Empty,
    Path,
    TowerSpot,
    Spawn,
    Exit
};

/// @brief Les deux routes que les ennemis empruntent.
///        ground : suit les cases Path de la grille (S -> # -> E).
///        air : segment droit spawn -> exit, pour les volants qui coupent.
struct MapPaths {
    std::vector<Vec2> ground;
    std::vector<Vec2> air;
};

/// @brief Grille de jeu chargee depuis un fichier ASCII.
class Map {
public:
    /// @throws std::runtime_error si le fichier est invalide ou introuvable.
    explicit Map(const std::string& filepath);

    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;

    CaseType case_at(int row, int col) const;

    int width() const;
    int height() const;
    int case_size() const;

    /// @brief Routes terrestre et aerienne, construites au chargement.
    const MapPaths& paths() const;

    const std::vector<Vec2>& tower_spots() const;

    Vec2 grid_to_pixel(int row, int col) const;
    std::pair<int, int> pixel_to_grid(Vec2 pos) const;

    /// @brief Utilise les tuiles si fournies via set_sprites, sinon rectangles
    ///        colores.
    void render(Renderer& renderer) const;

    /// @brief Sprites de tuiles : grass (fond + sous TowerSpot), path
    ///        (Path/Spawn/Exit), spot (overlay TowerSpot). nullables.
    void set_sprites(std::shared_ptr<Texture> grass,
                     std::shared_ptr<Texture> path,
                     std::shared_ptr<Texture> spot);

    /// @brief Grille toute Empty pour l'editeur (--editor).
    static std::unique_ptr<Map> empty(int width, int height);

    /// @brief Modifie une case et tente de reconstruire paths_/tower_spots_.
    ///        Si la grille n'est pas valide (pas exactement 1 spawn et 1 exit
    ///        relies), paths_.ground reste vide et is_playable() retourne false.
    void set_case(int row, int col, CaseType type);

    /// @throws std::runtime_error si le fichier ne peut pas etre ouvert.
    void save_to_file(const std::string& path) const;

    /// @brief Vrai si spawn et exit sont relies par un chemin marchable.
    [[nodiscard]] bool is_playable() const;

    /// @brief Inverse de char_to_case, exhaustif (unreachable sinon).
    static char case_to_char(CaseType type) noexcept;

    /// @brief Map vide invalide. Preferer Map::empty(w, h).
    Map() = default;

private:
    static constexpr int CASE_SIZE = 64;
    std::vector<std::vector<CaseType>> grid_;
    int width_ = 0;
    int height_ = 0;

    MapPaths paths_;
    std::vector<Vec2> tower_spots_;

    std::shared_ptr<Texture> grass_sprite_;
    std::shared_ptr<Texture> path_sprite_;
    std::shared_ptr<Texture> spot_sprite_;

    static CaseType char_to_case(char c);
    static bool is_walkable(CaseType type);

    std::vector<std::pair<int,int>> find_cases(CaseType type) const;

    /// @brief Assert si absente ou multiple.
    std::pair<int,int> find_unique_case(CaseType type) const;

    /// @brief Remplit ground puis air.
    void build_paths();
    void build_ground_path();
    void collect_tower_spots();

    /// @brief Recalcule paths_ et tower_spots_ si la grille est valide ;
    ///        les laisse vides sinon.
    void try_rebuild();
};

#endif
