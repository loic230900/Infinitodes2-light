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

    /// @brief type de case a la position (ligne, colonne)
    CaseType case_at(int row, int col) const;

    /// @brief Nombre de colonnes de la grille
    int width() const;

    /// @brief Nombre de lignes de la grille
    int height() const;

    /// @brief taille d'une case en pixels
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

    /// @brief Convertit une position pixel en indices grilles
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

private:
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

    /// @brief Trouve toutes les cases d'un type donne (positions grille)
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
};

#endif
