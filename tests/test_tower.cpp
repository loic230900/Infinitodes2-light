#include "doctest.h"
#include "Tower.hpp"

static std::vector<Vec2> make_test_path() {
    return {
        Vec2(0.0f, 0.0f),
        Vec2(100.0f, 0.0f),
        Vec2(200.0f, 0.0f)
    };
}

TEST_CASE("Tower : type et position apres construction") {
    Basic t({100.0f, 100.0f});
    CHECK(t.type() == TowerType::Basic);
    CHECK(t.position().x == doctest::Approx(100.0f));
    CHECK(t.position().y == doctest::Approx(100.0f));
}

TEST_CASE("Tower : chaque type a ses stats propres") {
    Basic    b({0.0f, 0.0f});
    Sniper   s({0.0f, 0.0f});
    Cannon   c({0.0f, 0.0f});
    Freezing f({0.0f, 0.0f});
    Antiair  a({0.0f, 0.0f});

    CHECK(s.range()  > b.range());   // sniper porte plus loin
    CHECK(c.damage() > b.damage());  // cannon frappe plus fort
    CHECK(f.damage() < b.damage());  // freezing fait peu de degats directs
    CHECK(a.range()  > b.range());   // antiair a une portee etendue
}

TEST_CASE("Tower : cost_of coherent entre types") {
    CHECK(Tower::cost_of(TowerType::Basic)    == 50);
    CHECK(Tower::cost_of(TowerType::Sniper)   == 100);
    CHECK(Tower::cost_of(TowerType::Cannon)   == 120);
    CHECK(Tower::cost_of(TowerType::Freezing) == 80);
    CHECK(Tower::cost_of(TowerType::Antiair)  == 90);
}

TEST_CASE("Tower : fabrique cree le bon type") {
    auto basic   = Tower::create(TowerType::Basic,   {0.0f, 0.0f});
    auto sniper  = Tower::create(TowerType::Sniper,  {0.0f, 0.0f});
    auto antiair = Tower::create(TowerType::Antiair, {0.0f, 0.0f});

    CHECK(basic->type()   == TowerType::Basic);
    CHECK(sniper->type()  == TowerType::Sniper);
    CHECK(antiair->type() == TowerType::Antiair);
}

TEST_CASE("Tower : can_target par defaut accepte tout") {
    auto path = make_test_path();
    Regular reg(path);
    Heli    heli(path);

    Basic b({0.0f, 0.0f});
    CHECK(b.can_target(reg));
    CHECK(b.can_target(heli));
}

TEST_CASE("Tower : Antiair ne cible que les ennemis volants") {
    auto path = make_test_path();
    Regular reg(path);
    Heli    heli(path);
    Jet     jet(path);

    Antiair a({0.0f, 0.0f});
    CHECK_FALSE(a.can_target(reg));
    CHECK(a.can_target(heli));
    CHECK(a.can_target(jet));
}

TEST_CASE("Tower : update sans ennemis reste stable") {
    Basic b({100.0f, 100.0f});
    std::vector<std::unique_ptr<Enemy>> empty;

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, empty);
    }
    // pas de crash, position inchangee
    CHECK(b.position().x == doctest::Approx(100.0f));
}

TEST_CASE("Tower : update avec ennemi dans portee ne crashe pas") {
    auto path = make_test_path();
    Basic b({50.0f, 0.0f});    // range 150, enemy a (0,0) -> distance 50

    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, enemies);
    }
    // pas d'assertion stricte : sans projectile, l'ennemi est intact
    CHECK(enemies.front()->is_alive());
}

TEST_CASE("Tower : update ignore les ennemis hors portee") {
    auto path = make_test_path();
    Basic b({1000.0f, 1000.0f});    // loin, hors range

    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, enemies);
    }
    CHECK(enemies.front()->is_alive());
}
