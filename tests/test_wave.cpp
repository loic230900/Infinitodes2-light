#include "doctest.h"
#include "world/Wave.hpp"
#include <fstream>

/// @brief Cree un paths a un seul chemin pour les tests mono-path
static std::vector<std::vector<Vec2>> make_test_paths() {
    return { { {0.0f, 0.0f}, {100.0f, 0.0f}, {200.0f, 0.0f} } };
}

TEST_CASE("WaveManager : etat initial") {
    WaveManager wm(4);
    CHECK_FALSE(wm.spawning());
    CHECK_FALSE(wm.counting_down());
    CHECK(wm.current_wave_number() == 0);
    CHECK(wm.total_waves() > 0);
    CHECK_FALSE(wm.all_waves_spawned());
}

TEST_CASE("WaveManager : premiere vague attend Entree") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    // simuler 10 secondes sans Entree
    for (int i = 0; i < 600; ++i) {
        wm.update(0.016f, enemies, paths);
    }

    CHECK(enemies.empty());
    CHECK(wm.current_wave_number() == 0);
}

TEST_CASE("WaveManager : call_next_wave lance la premiere vague") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();
    CHECK(wm.spawning());
    CHECK(wm.current_wave_number() == 1);

    wm.update(0.016f, enemies, paths);
    CHECK(enemies.size() == 1);
}

TEST_CASE("WaveManager : vague complete apres tous les spawns") {
    auto paths = make_test_paths();
    WaveManager wm(4);    // scale x1.0, vague 1 = 5 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, paths);
    }

    CHECK_FALSE(wm.spawning());
    CHECK(enemies.size() == 5);
}

TEST_CASE("WaveManager : attend carte vide avant countdown") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, paths);
    }

    // spawn fini mais ennemis presents : pas de countdown
    CHECK_FALSE(wm.spawning());
    CHECK_FALSE(wm.counting_down());

    // simuler le nettoyage par Game
    enemies.clear();
    wm.notify_map_clear();

    CHECK(wm.counting_down());
    CHECK(wm.time_until_next_wave() > 0.0f);
}

TEST_CASE("WaveManager : countdown auto-lance la vague suivante") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, paths);
    }
    enemies.clear();
    wm.notify_map_clear();

    // simuler 6 secondes (countdown = 5s)
    for (int i = 0; i < 60; ++i) {
        wm.update(0.1f, enemies, paths);
    }

    CHECK(wm.current_wave_number() == 2);
    CHECK(enemies.size() > 0);
}

TEST_CASE("WaveManager : call_next_wave saute le countdown") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, paths);
    }
    enemies.clear();
    wm.notify_map_clear();

    CHECK(wm.counting_down());
    wm.call_next_wave();
    CHECK(wm.spawning());
    CHECK(wm.current_wave_number() == 2);
}

TEST_CASE("WaveManager : call_next_wave ignore pendant le spawn") {
    WaveManager wm(4);
    wm.call_next_wave();

    int wave = wm.current_wave_number();
    wm.call_next_wave();    // doit etre ignore
    CHECK(wm.current_wave_number() == wave);
}

TEST_CASE("WaveManager : scaling avec plus de tower spots") {
    auto paths = make_test_paths();
    WaveManager wm(8);    // scale x2.0, vague 1 = 10 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 500; ++i) {
        wm.update(0.1f, enemies, paths);
    }

    CHECK(enemies.size() == 10);
}

TEST_CASE("WaveManager : scaling avec moins de tower spots") {
    auto paths = make_test_paths();
    WaveManager wm(2);    // scale x0.5, vague 1 = 3 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, paths);
    }

    CHECK(enemies.size() == 3);
}

TEST_CASE("WaveManager : all_waves_spawned apres la derniere") {
    auto paths = make_test_paths();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    int total = wm.total_waves();
    for (int w = 0; w < total; ++w) {
        for (int i = 0; i < 500; ++i) {
            wm.update(0.1f, enemies, paths);
        }

        enemies.clear();
        wm.notify_map_clear();

        if (w + 1 < total) {
            for (int i = 0; i < 60; ++i) {
                wm.update(0.1f, enemies, paths);
            }
        }
    }

    CHECK(wm.all_waves_spawned());
}

TEST_CASE("WaveManager : route_for aiguille les volants sur paths[1]") {
    const std::vector<std::vector<Vec2>> paths = {
        { {0.0f, 0.0f} },      // principal
        { {500.0f, 500.0f} }   // alternatif
    };

    // Volants -> paths[1]
    CHECK(&WaveManager::route_for(EnemyType::Heli, paths) == &paths[1]);
    CHECK(&WaveManager::route_for(EnemyType::Jet,  paths) == &paths[1]);

    // Terrestres -> paths[0]
    CHECK(&WaveManager::route_for(EnemyType::Regular, paths) == &paths[0]);
    CHECK(&WaveManager::route_for(EnemyType::Fast,    paths) == &paths[0]);
    CHECK(&WaveManager::route_for(EnemyType::Strong,  paths) == &paths[0]);
    CHECK(&WaveManager::route_for(EnemyType::Armored, paths) == &paths[0]);
}

TEST_CASE("WaveManager : route_for fallback sur paths[0] si pas de path alt") {
    const std::vector<std::vector<Vec2>> paths = {
        { {42.0f, 42.0f} }
    };

    // Aucun path alternatif -> tout le monde sur paths[0], y compris les volants
    CHECK(&WaveManager::route_for(EnemyType::Heli,    paths) == &paths[0]);
    CHECK(&WaveManager::route_for(EnemyType::Jet,     paths) == &paths[0]);
    CHECK(&WaveManager::route_for(EnemyType::Regular, paths) == &paths[0]);
}

TEST_CASE("WaveManager : chargement depuis fichier") {
    const std::string path = "/tmp/test_waves_load.txt";
    {
        std::ofstream f(path);
        f << "# Commentaire en debut de fichier\n";
        f << "Regular:5:1.0\n";
        f << "\n";
        f << "Fast:3:0.5 Strong:2:1.5\n";
        f << "  # ligne entierement commentee\n";
        f << "Heli:1:1.2  # commentaire de fin de ligne\n";
    }

    WaveManager wm(4, path);
    CHECK(wm.total_waves() == 3);
}

TEST_CASE("WaveManager : fallback defaults si fichier absent") {
    WaveManager wm(4, "/non/existant/path.waves");
    CHECK(wm.total_waves() == 5);
}

TEST_CASE("WaveManager : fallback defaults sur fichier vide") {
    const std::string path = "/tmp/test_waves_empty.txt";
    {
        std::ofstream f(path);
        f << "# uniquement des commentaires\n";
        f << "\n";
        f << "   \n";
    }
    WaveManager wm(4, path);
    CHECK(wm.total_waves() == 5);
}

TEST_CASE("WaveManager : fallback defaults sur token mal forme") {
    const std::string path = "/tmp/test_waves_bad.txt";
    {
        std::ofstream f(path);
        f << "Regular-5-1.0\n";
    }
    WaveManager wm(4, path);
    CHECK(wm.total_waves() == 5);
}

TEST_CASE("WaveManager : fallback defaults sur type d'ennemi inconnu") {
    const std::string path = "/tmp/test_waves_unknown.txt";
    {
        std::ofstream f(path);
        f << "Bidon:5:1.0\n";
    }
    WaveManager wm(4, path);
    CHECK(wm.total_waves() == 5);
}

TEST_CASE("WaveManager : scaling applique aux vagues lues depuis fichier") {
    const std::string path = "/tmp/test_waves_scale.txt";
    {
        std::ofstream f(path);
        f << "Regular:4:1.0\n";
    }
    auto paths = make_test_paths();
    WaveManager wm(8, path);   // scale x2.0 -> 8 ennemis attendus
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();
    for (int i = 0; i < 500; ++i) {
        wm.update(0.1f, enemies, paths);
    }
    CHECK(enemies.size() == 8);
}
