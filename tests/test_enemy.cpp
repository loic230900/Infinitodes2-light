#include "doctest.h"
#include "Enemy.hpp"

/// @brief Cree un chemin simple en ligne droite pour les tests
static std::vector<Vec2> make_test_path() {
    return {
        Vec2(0.0f, 0.0f),
        Vec2(100.0f, 0.0f),
        Vec2(200.0f, 0.0f)
    };
}

TEST_CASE("Enemy : etat initial") {
    auto path = make_test_path();
    Regular enemy(path);

    CHECK(enemy.is_alive());
    CHECK_FALSE(enemy.has_reached_exit());
    CHECK(enemy.hp() == doctest::Approx(100.0f));
    CHECK(enemy.max_hp() == doctest::Approx(100.0f));
    CHECK(enemy.position().x == doctest::Approx(0.0f));
    CHECK(enemy.position().y == doctest::Approx(0.0f));
    CHECK(enemy.type() == EnemyType::Regular);
    CHECK_FALSE(enemy.is_flying());
    CHECK(enemy.armor() == doctest::Approx(0.0f));
}



TEST_CASE("Enemy : deplacement le long du chemin") {
    auto path = make_test_path();
    Regular enemy(path);

    // Regular: speed = 80 px/s, delta = 1s -> avance de 80px
    enemy.update(1.0f);

    CHECK(enemy.position().x == doctest::Approx(80.0f));
    CHECK(enemy.position().y == doctest::Approx(0.0f));
    CHECK_FALSE(enemy.has_reached_exit());
}

TEST_CASE("Enemy : traverse plusieurs waypoints en une frame") {
    auto path = make_test_path();
    Fast enemy(path);

    // Fast: speed = 150 px/s, delta = 1s -> 150px, depasse le waypoint a 100px
    enemy.update(1.0f);

    CHECK(enemy.position().x == doctest::Approx(150.0f));
    CHECK_FALSE(enemy.has_reached_exit());
}

TEST_CASE("Enemy : atteint la sortie") {
    auto path = make_test_path();
    Regular enemy(path);

    // 3s a 80 px/s = 240px, chemin fait 200px -> sorti
    enemy.update(3.0f);

    CHECK(enemy.has_reached_exit());
}

TEST_CASE("Enemy : degats sans armure") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.take_damage(40.0f);

    CHECK(enemy.hp() == doctest::Approx(60.0f));
    CHECK(enemy.is_alive());
}

TEST_CASE("Enemy : degats avec armure") {
    auto path = make_test_path();
    Armored enemy(path);

    // Armored: 180 HP, 50% armor
    enemy.take_damage(100.0f);

    // degats effectifs = 100 * (1 - 0.5) = 50
    CHECK(enemy.hp() == doctest::Approx(130.0f));
    CHECK(enemy.is_alive());
}

TEST_CASE("Enemy : mort") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.take_damage(150.0f);

    CHECK_FALSE(enemy.is_alive());
    CHECK(enemy.hp() == doctest::Approx(0.0f));
}

TEST_CASE("Enemy : slow effect reduit la vitesse") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.apply_slow(0.5f, 2.0f);
    enemy.update(1.0f);

    // vitesse effective = 80 * 0.5 = 40 px/s pendant 1s
    CHECK(enemy.position().x == doctest::Approx(40.0f));
}

TEST_CASE("Enemy : slow expire et vitesse restauree") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.apply_slow(0.5f, 0.5f);

    // 0.5s a vitesse reduite : 80 * 0.5 * 0.5 = 20px
    enemy.update(0.5f);
    CHECK(enemy.position().x == doctest::Approx(20.0f));

    // slow a expire, vitesse normale : 80 * 1.0 = 80px
    enemy.update(1.0f);
    CHECK(enemy.position().x == doctest::Approx(100.0f));
}

TEST_CASE("Enemy : types volants") {
    auto path = make_test_path();
    Heli heli(path);
    Jet jet(path);
    Regular reg(path);

    CHECK(heli.is_flying());
    CHECK(jet.is_flying());
    CHECK_FALSE(reg.is_flying());
}

TEST_CASE("Enemy : ennemi mort ne bouge plus") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.take_damage(200.0f);
    Vec2 pos_avant = enemy.position();
    enemy.update(1.0f);

    CHECK(enemy.position().x == doctest::Approx(pos_avant.x));
    CHECK(enemy.position().y == doctest::Approx(pos_avant.y));
}

TEST_CASE("Enemy : ennemi sorti ne bouge plus") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.update(5.0f); // largement assez pour sortir
    CHECK(enemy.has_reached_exit());

    Vec2 pos_avant = enemy.position();
    enemy.update(1.0f);

    CHECK(enemy.position().x == doctest::Approx(pos_avant.x));
}

TEST_CASE("Enemy : reward par type") {
    auto path = make_test_path();
    Regular r(path);
    Strong  s(path);
    Heli    h(path);

    CHECK(r.reward() == 10);
    CHECK(s.reward() == 25);    // strong donne plus
    CHECK(h.reward() == 15);
    CHECK(s.reward() > r.reward());
}
