#include "doctest.h"
#include "world/Map.hpp"
#include <fstream>
#include <cstdio>

/// @brief Cree un fichier temporaire de carte pour les tests
static std::string create_test_map(const std::string& content) {
    std::string path = "test_map_tmp.txt";
    std::ofstream out(path);
    out << content;
    out.close();
    return path;
}

/// @brief Supprime le fichier temporaire
static void remove_test_map(const std::string& path) {
    std::remove(path.c_str());
}

TEST_CASE("Map : chargement et dimensions") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);

    CHECK(map.width()  == 3);
    CHECK(map.height() == 3);
    CHECK(map.case_size() == 64);

    remove_test_map(path);
}

TEST_CASE("Map : types de cases corrects") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);

    CHECK(map.case_at(0, 0) == CaseType::Spawn);
    CHECK(map.case_at(0, 1) == CaseType::Path);
    CHECK(map.case_at(0, 2) == CaseType::Empty);
    CHECK(map.case_at(1, 0) == CaseType::Empty);
    CHECK(map.case_at(1, 1) == CaseType::Path);
    CHECK(map.case_at(1, 2) == CaseType::TowerSpot);
    CHECK(map.case_at(2, 2) == CaseType::Exit);

    remove_test_map(path);
}

TEST_CASE("Map : chemin ordonne du spawn a l exit") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);
    const auto& chemins = map.paths();

    // 2 paths: [0] terrestre trace sur la grille, [1] aerien (ligne droite)
    REQUIRE(chemins.size() == 2);
    const auto& chemin = chemins[0];

    // chemin terrestre : S(0,0) -> #(0,1) -> #(1,1) -> #(2,1) -> E(2,2) = 5 cases
    REQUIRE(chemin.size() == 5);

    // premier waypoint = centre du Spawn (0,0) = pixel (32, 32)
    CHECK(chemin.front().x == doctest::Approx(32.0f));
    CHECK(chemin.front().y == doctest::Approx(32.0f));

    // dernier waypoint = centre de l Exit (2,2) = pixel (160, 160)
    CHECK(chemin.back().x == doctest::Approx(160.0f));
    CHECK(chemin.back().y == doctest::Approx(160.0f));

    remove_test_map(path);
}

TEST_CASE("Map : emplacements de tours") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);
    const auto& spots = map.tower_spots();

    // un seul TowerSpot a (1,2) = pixel (160, 96)
    REQUIRE(spots.size() == 1);
    CHECK(spots[0].x == doctest::Approx(160.0f));
    CHECK(spots[0].y == doctest::Approx(96.0f));

    remove_test_map(path);
}

TEST_CASE("Map : conversion grille vers pixel") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);

    // case (0,0) -> centre = (32, 32)
    Vec2 p = map.grid_to_pixel(0, 0);
    CHECK(p.x == doctest::Approx(32.0f));
    CHECK(p.y == doctest::Approx(32.0f));

    // case (1,2) -> centre = (160, 96)
    Vec2 p2 = map.grid_to_pixel(1, 2);
    CHECK(p2.x == doctest::Approx(160.0f));
    CHECK(p2.y == doctest::Approx(96.0f));

    remove_test_map(path);
}

TEST_CASE("Map : conversion pixel vers grille") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);

    // pixel (100, 70) -> col 100/64=1, row 70/64=1 -> (1, 1)
    auto [row, col] = map.pixel_to_grid(Vec2(100.0f, 70.0f));
    CHECK(row == 1);
    CHECK(col == 1);

    remove_test_map(path);
}

TEST_CASE("Map : fichier introuvable leve une exception") {
    CHECK_THROWS_AS(Map("fichier_inexistant.txt"), std::runtime_error);
}

TEST_CASE("Map : set_sprites accepte des shared_ptr nuls (fallback rectangle preserve)") {
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);
    // Setter doit etre tolerant aux sprites manquants : c'est le contrat documente
    // qui rend Map utilisable hors contexte SDL_image (test, build minimal, asset manquant).
    // Pas de SDL ici, on verifie juste l'API et l'absence d'effet de bord sur l'etat fonctionnel.
    map.set_sprites(nullptr, nullptr, nullptr);

    CHECK(map.width() == 3);
    CHECK(map.height() == 3);
    CHECK(map.tower_spots().size() == 1);
    CHECK(map.paths().size() == 2);
    CHECK(map.paths()[0].size() == 5);

    remove_test_map(path);
}

TEST_CASE("Map : empty produit une grille toute Empty et n'est pas jouable") {
    auto map = Map::empty(5, 3);

    REQUIRE(map != nullptr);
    CHECK(map->width()  == 5);
    CHECK(map->height() == 3);

    for (int r = 0; r < map->height(); ++r) {
        for (int c = 0; c < map->width(); ++c) {
            CHECK(map->case_at(r, c) == CaseType::Empty);
        }
    }
    CHECK_FALSE(map->is_playable());
    CHECK(map->paths().empty());
    CHECK(map->tower_spots().empty());
}

TEST_CASE("Map : set_case modifie une case et rafraichit tower_spots") {
    auto map = Map::empty(4, 3);

    map->set_case(1, 2, CaseType::TowerSpot);
    CHECK(map->case_at(1, 2) == CaseType::TowerSpot);
    CHECK(map->case_at(0, 0) == CaseType::Empty);
    CHECK(map->tower_spots().size() == 1);

    map->set_case(1, 2, CaseType::Empty);
    CHECK(map->tower_spots().empty());
}

TEST_CASE("Map : is_playable detecte un trace spawn-exit valide puis coupe") {
    auto map = Map::empty(5, 1);
    map->set_case(0, 0, CaseType::Spawn);
    map->set_case(0, 1, CaseType::Path);
    map->set_case(0, 2, CaseType::Path);
    map->set_case(0, 3, CaseType::Path);
    map->set_case(0, 4, CaseType::Exit);

    REQUIRE(map->is_playable());

    map->set_case(0, 2, CaseType::Empty);
    CHECK_FALSE(map->is_playable());
}

TEST_CASE("Map : save_to_file produit un fichier round-trip") {
    auto map = Map::empty(5, 1);
    map->set_case(0, 0, CaseType::Spawn);
    map->set_case(0, 1, CaseType::Path);
    map->set_case(0, 2, CaseType::Path);
    map->set_case(0, 3, CaseType::Path);
    map->set_case(0, 4, CaseType::Exit);
    REQUIRE(map->is_playable());

    const std::string path = "test_editor_roundtrip.txt";
    map->save_to_file(path);

    Map reloaded(path);
    CHECK(reloaded.width()  == 5);
    CHECK(reloaded.height() == 1);
    CHECK(reloaded.case_at(0, 0) == CaseType::Spawn);
    CHECK(reloaded.case_at(0, 2) == CaseType::Path);
    CHECK(reloaded.case_at(0, 4) == CaseType::Exit);
    CHECK(reloaded.is_playable());

    remove_test_map(path);
}

TEST_CASE("Map : case_to_char round-trip ASCII pour toutes les cases") {
    // grille 5x2 jouable (S###E ligne 0) avec en plus un TowerSpot et un Empty
    // sur la ligne 1 -> couvre les 5 caracteres ASCII en un round-trip
    auto map = Map::empty(5, 2);
    map->set_case(0, 0, CaseType::Spawn);
    map->set_case(0, 1, CaseType::Path);
    map->set_case(0, 2, CaseType::Path);
    map->set_case(0, 3, CaseType::Path);
    map->set_case(0, 4, CaseType::Exit);
    map->set_case(1, 2, CaseType::TowerSpot);
    REQUIRE(map->is_playable());

    const std::string path = "test_editor_chars.txt";
    map->save_to_file(path);

    Map reloaded(path);
    CHECK(reloaded.case_at(0, 0) == CaseType::Spawn);
    CHECK(reloaded.case_at(0, 2) == CaseType::Path);
    CHECK(reloaded.case_at(0, 4) == CaseType::Exit);
    CHECK(reloaded.case_at(1, 2) == CaseType::TowerSpot);
    CHECK(reloaded.case_at(1, 0) == CaseType::Empty);

    remove_test_map(path);
}

TEST_CASE("Map : paths[1] est la ligne droite spawn-exit pour les volants") {
    // Meme carte en L que les autres cas : terrestre fait 5 cases,
    // aerien doit etre reduit a {spawn, exit} (2 points) quelle que soit la forme.
    std::string path = create_test_map(
        "S#.\n"
        ".#T\n"
        ".#E\n"
    );

    Map map(path);
    const auto& chemins = map.paths();

    REQUIRE(chemins.size() == 2);

    // Path aerien : exactement 2 points, memes extremites que le terrestre.
    const auto& aerien = chemins[1];
    REQUIRE(aerien.size() == 2);
    CHECK(aerien.front().x == doctest::Approx(chemins[0].front().x));
    CHECK(aerien.front().y == doctest::Approx(chemins[0].front().y));
    CHECK(aerien.back().x  == doctest::Approx(chemins[0].back().x));
    CHECK(aerien.back().y  == doctest::Approx(chemins[0].back().y));

    remove_test_map(path);
}

