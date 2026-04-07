#include "doctest.h"
#include "Wave.hpp"

static std::vector<Vec2> make_test_path() {
    return { {0.0f, 0.0f}, {100.0f, 0.0f}, {200.0f, 0.0f} };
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
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    // simuler 10 secondes sans Entree
    for (int i = 0; i < 600; ++i) {
        wm.update(0.016f, enemies, path);
    }

    CHECK(enemies.empty());
    CHECK(wm.current_wave_number() == 0);
}

TEST_CASE("WaveManager : call_next_wave lance la premiere vague") {
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();
    CHECK(wm.spawning());
    CHECK(wm.current_wave_number() == 1);

    wm.update(0.016f, enemies, path);
    CHECK(enemies.size() == 1);
}

TEST_CASE("WaveManager : vague complete apres tous les spawns") {
    auto path = make_test_path();
    WaveManager wm(4);    // scale x1.0, vague 1 = 5 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, path);
    }

    CHECK_FALSE(wm.spawning());
    CHECK(enemies.size() == 5);
}

TEST_CASE("WaveManager : attend carte vide avant countdown") {
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, path);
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
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, path);
    }
    enemies.clear();
    wm.notify_map_clear();

    // simuler 6 secondes (countdown = 5s)
    for (int i = 0; i < 60; ++i) {
        wm.update(0.1f, enemies, path);
    }

    CHECK(wm.current_wave_number() == 2);
    CHECK(enemies.size() > 0);
}

TEST_CASE("WaveManager : call_next_wave saute le countdown") {
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, path);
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
    auto path = make_test_path();
    WaveManager wm(8);    // scale x2.0, vague 1 = 10 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 500; ++i) {
        wm.update(0.1f, enemies, path);
    }

    CHECK(enemies.size() == 10);
}

TEST_CASE("WaveManager : scaling avec moins de tower spots") {
    auto path = make_test_path();
    WaveManager wm(2);    // scale x0.5, vague 1 = 3 Regular
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    for (int i = 0; i < 200; ++i) {
        wm.update(0.1f, enemies, path);
    }

    CHECK(enemies.size() == 3);
}

TEST_CASE("WaveManager : all_waves_spawned apres la derniere") {
    auto path = make_test_path();
    WaveManager wm(4);
    std::vector<std::unique_ptr<Enemy>> enemies;

    wm.call_next_wave();

    int total = wm.total_waves();
    for (int w = 0; w < total; ++w) {
        for (int i = 0; i < 500; ++i) {
            wm.update(0.1f, enemies, path);
        }

        enemies.clear();
        wm.notify_map_clear();

        if (w + 1 < total) {
            for (int i = 0; i < 60; ++i) {
                wm.update(0.1f, enemies, path);
            }
        }
    }

    CHECK(wm.all_waves_spawned());
}
