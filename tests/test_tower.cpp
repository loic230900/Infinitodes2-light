#include "doctest.h"
#include "Tower.hpp"
#include "Projectile.hpp"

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
    std::vector<std::unique_ptr<Projectile>> projectiles;

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, empty, projectiles);
    }
    CHECK(b.position().x == doctest::Approx(100.0f));
    CHECK(projectiles.empty());
}


TEST_CASE("Tower : update avec ennemi dans portee ne crashe pas") {
    auto path = make_test_path();
    Basic b({50.0f, 0.0f});

    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    std::vector<std::unique_ptr<Projectile>> projectiles;

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, enemies, projectiles);
    }
    CHECK(enemies.front()->is_alive());
}


TEST_CASE("Tower : update ignore les ennemis hors portee") {
    auto path = make_test_path();
    Basic b({1000.0f, 1000.0f});    // loin, hors range

    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    std::vector<std::unique_ptr<Projectile>> projectiles;

    for (int i = 0; i < 60; ++i) {
        b.update(0.016f, enemies, projectiles);
    }
    CHECK(enemies.front()->is_alive());
    CHECK(projectiles.empty());   // hors portee : aucun tir
}

TEST_CASE("Tower : emet un projectile quand cible en portee") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    std::vector<std::unique_ptr<Projectile>> projectiles;

    Basic b({50.0f, 0.0f});   // ennemi a (0,0), dans range 150

    // laisser le temps a la tour de tourner et tirer
    for (int i = 0; i < 120; ++i) {
        b.update(0.016f, enemies, projectiles);
    }

    CHECK(projectiles.size() >= 1);
}

TEST_CASE("Tower : Freezing emet un SlowProjectile") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    std::vector<std::unique_ptr<Projectile>> projectiles;

    Freezing f({50.0f, 0.0f});

    for (int i = 0; i < 120; ++i) {
        f.update(0.016f, enemies, projectiles);
    }

    REQUIRE(projectiles.size() >= 1);

    // verifier via dynamic_cast qu'il s'agit bien d'un SlowProjectile
    const SlowProjectile* slow =
        dynamic_cast<const SlowProjectile*>(projectiles.front().get());
    CHECK(slow != nullptr);
}

TEST_CASE("Tower : niveau initial est 0, peut etre amelioree") {
    Basic b({0.0f, 0.0f});
    CHECK(b.upgrade_level() == 0);
    CHECK(b.can_upgrade());
    CHECK(b.upgrade_cost() > 0);
}

TEST_CASE("Tower : upgrade incremente le niveau et renforce les stats") {
    Basic b({0.0f, 0.0f});
    const float dmg_before   = b.damage();
    const float range_before = b.range();

    b.upgrade();

    CHECK(b.upgrade_level() == 1);
    CHECK(b.damage() > dmg_before);
    CHECK(b.range()  > range_before);
}

TEST_CASE("Tower : cout d'upgrade croit avec le niveau") {
    Basic b({0.0f, 0.0f});
    const int cost_0 = b.upgrade_cost();

    b.upgrade();
    const int cost_1 = b.upgrade_cost();

    CHECK(cost_1 > cost_0);
}

TEST_CASE("Tower : ne peut pas upgrader au-dela du niveau max") {
    Basic b({0.0f, 0.0f});
    for (int i = 0; i < Tower::MAX_UPGRADE_LEVEL; ++i) {
        REQUIRE(b.can_upgrade());
        b.upgrade();
    }
    CHECK(b.upgrade_level() == Tower::MAX_UPGRADE_LEVEL);
    CHECK_FALSE(b.can_upgrade());
    CHECK(b.upgrade_cost() == 0);
}

TEST_CASE("Tower : upgrade au max ne change rien") {
    Basic b({0.0f, 0.0f});
    while (b.can_upgrade()) b.upgrade();

    const float dmg   = b.damage();
    const int   level = b.upgrade_level();

    b.upgrade();   // no-op attendu

    CHECK(b.damage() == doctest::Approx(dmg));
    CHECK(b.upgrade_level() == level);
}

TEST_CASE("Tower : upgrade polymorphe sur tous les types") {
    // via std::unique_ptr<Tower> : verifie que l'upgrade passe par
    // l'interface de base, sans virtual
    auto sniper = Tower::create(TowerType::Sniper, {0.0f, 0.0f});
    const float r = sniper->range();
    sniper->upgrade();
    CHECK(sniper->range() > r);
    CHECK(sniper->upgrade_level() == 1);
}

TEST_CASE("Tower : stats() reflete l'etat interne courant") {
    Basic b({0.0f, 0.0f});
    const TowerStats s = b.stats();
    CHECK(s.damage           == doctest::Approx(b.damage()));
    CHECK(s.range            == doctest::Approx(b.range()));
    CHECK(s.attack_speed     == doctest::Approx(1.0f));
    CHECK(s.projectile_speed == doctest::Approx(300.0f));
}

TEST_CASE("Tower : stats() suit chaque upgrade applique") {
    Basic b({0.0f, 0.0f});
    const TowerStats s0 = b.stats();

    b.upgrade();
    const TowerStats s1 = b.stats();

    CHECK(s1.damage       > s0.damage);
    CHECK(s1.range        > s0.range);
    CHECK(s1.attack_speed > s0.attack_speed);
    CHECK(s1.projectile_speed == doctest::Approx(s0.projectile_speed));
}

TEST_CASE("Tower : next_level_stats() applique les multiplicateurs virtuellement") {
    Basic b({0.0f, 0.0f});
    const TowerStats cur = b.stats();
    const TowerStats nx  = b.next_level_stats();

    CHECK(nx.damage           == doctest::Approx(cur.damage       * 1.25f));
    CHECK(nx.range            == doctest::Approx(cur.range        * 1.15f));
    CHECK(nx.attack_speed     == doctest::Approx(cur.attack_speed * 1.10f));
    CHECK(nx.projectile_speed == doctest::Approx(cur.projectile_speed));

    // la tour n'est pas mutee: l'appel est purement const
    CHECK(b.stats().damage == doctest::Approx(cur.damage));
    CHECK(b.upgrade_level() == 0);
}

TEST_CASE("Tower : next_level_stats() au niveau max retourne stats() sans crash") {
    Basic b({0.0f, 0.0f});
    while (b.can_upgrade()) b.upgrade();
    REQUIRE(b.upgrade_level() == Tower::MAX_UPGRADE_LEVEL);

    const TowerStats cur = b.stats();
    const TowerStats nx  = b.next_level_stats();

    CHECK(nx.damage           == doctest::Approx(cur.damage));
    CHECK(nx.range            == doctest::Approx(cur.range));
    CHECK(nx.attack_speed     == doctest::Approx(cur.attack_speed));
    CHECK(nx.projectile_speed == doctest::Approx(cur.projectile_speed));
}

TEST_CASE("Tower : base_stats_of coherent avec une instance fraiche") {
    const TowerStats via_static   = Tower::base_stats_of(TowerType::Sniper);
    Sniper fresh({0.0f, 0.0f});
    const TowerStats via_instance = fresh.stats();

    CHECK(via_static.damage           == doctest::Approx(via_instance.damage));
    CHECK(via_static.range            == doctest::Approx(via_instance.range));
    CHECK(via_static.attack_speed     == doctest::Approx(via_instance.attack_speed));
    CHECK(via_static.projectile_speed == doctest::Approx(via_instance.projectile_speed));
}
