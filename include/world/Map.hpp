#ifndef MAP_HPP
#define MAP_HPP

#include "Vec2.hpp"
#include <vector>
#include <string>
#include <utility>
#include <memory>

class Renderer;
class Texture;

/// @brief types de cases de la carte
enum class CaseType {
    Empty,      ///< fond
    Path,       ///< chemin
    TowerSpot,  ///< emplacement pour tours
    Spawn,      ///< point de depart
    Exit        ///< point d'arrivee
};

/// @brief grille de jeu chargee depuis un fichier ASCII
class Map {
public:
    /// @brief Charge une carte depuis un fichier texte
    /// @param filepath Chemin vers le fichier .txt
    /// @throws std::runtime_error si le fichier est invalide ou introuvable
    explicit Map(const std::string& filepath);

    /// @brief Ressource lourde, pas de raison de copier la carte
    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;

    CaseType case_at(int row, int col) const;

    int width() const;
    int height() const;
    int case_size() const;

    /// @brief Chemins de la carte, indexes par type de route.
    ///        paths()[0] : chemin terrestre trace sur la grille (S -> # -> E).
    ///        paths()[1] : segment droit spawn -> exit, pour les volants qui
    ///                     n'ont pas besoin de suivre le terrain.
    ///        Toujours 2 entrees, construites au chargement.
    const std::vector<std::vector<Vec2>>& paths() const;

    /// @brief Centres des emplacements de tours, en coordonnees pixel
    const std::vector<Vec2>& tower_spots() const;

    /// @brief Convertit une position grille en pixel -> centre de la case
    Vec2 grid_to_pixel(int row, int col) const;

    std::pair<int, int> pixel_to_grid(Vec2 pos) const;

    /// @brief Dessine la carte. Utilise les tuiles si elles ont ete fournies
    ///        via set_sprites, sinon retombe sur des rectangles colores.
    void render(Renderer& renderer) const;

    /// @brief Associe les sprites de tuiles a la carte (nullable: fallback rect).
    /// @param grass Texture de fond (cases Empty et sous les TowerSpot)
    /// @param path  Texture de chemin (cases Path, Spawn, Exit)
    /// @param spot  Texture du socle de tour (overlay sur TowerSpot)
    void set_sprites(std::shared_ptr<Texture> grass,
                     std::shared_ptr<Texture> path,
                     std::shared_ptr<Texture> spot);

    /// @brief Construit une grille toute Empty, sans path ni tower_spots.
    ///        Sert l'editeur de cartes (--editor) qui peint case par case.
    static std::unique_ptr<Map> empty(int width, int height);

    /// @brief Modifie une case et tente de reconstruire paths_/tower_spots_.
    ///        Si la grille n'est pas encore valide (pas exactement 1 spawn et
    ///        1 exit relies), paths_ reste vide, is_playable() retourne false.
    void set_case(int row, int col, CaseType type);

    /// @brief Ecrit la grille en ASCII (memes caracteres que char_to_case).
    /// @throws std::runtime_error si le fichier ne peut pas etre ouvert
    void save_to_file(const std::string& path) const;

    /// @brief Vrai si spawn et exit sont relies par un chemin marchable continu.
    [[nodiscard]] bool is_playable() const;

    /// @brief Inverse de char_to_case, exhaustif sur l'enum (unreachable sinon).
    static char case_to_char(CaseType type) noexcept;

private:
    Map() = default;

    static constexpr int CASE_SIZE = 64;
    std::vector<std::vector<CaseType>> grid_;
    int width_  = 0;
    int height_ = 0;

    /// @brief Paths indexes par type de route : [0] terrestre, [1] aerien.
    std::vector<std::vector<Vec2>> paths_;
    std::vector<Vec2>              tower_spots_;

    std::shared_ptr<Texture> grass_sprite_;  ///< nullable
    std::shared_ptr<Texture> path_sprite_;   ///< nullable
    std::shared_ptr<Texture> spot_sprite_;   ///< nullable

    /// @brief Convertit un caractere du fichier ASCII en CaseType
    static CaseType char_to_case(char c);

    /// @brief vrai si case marchable (pour le path terrestre)
    static bool is_walkable(CaseType type);

    std::vector<std::pair<int,int>> find_cases(CaseType type) const;

    /// @brief Trouve la premiere case d'un type donne, assert si absente ou multiple
    std::pair<int,int> find_unique_case(CaseType type) const;

    /// @brief Remplit paths_[0] (terrestre) par parcours de voisinage,
    ///        puis paths_[1] (aerien) = segment droit spawn -> exit.
    void build_paths();

    /// @brief Parcours gourmand des cases walkable, remplit paths_[0]
    void build_ground_path();

    /// @brief Remplit tower_spots en scannant grille
    void collect_tower_spots();

    /// @brief Apres edition d'une case, recalcule paths_ et tower_spots_ si la
    ///        grille est valide ; les laisse vides sinon.
    void try_rebuild();
};

#endif
