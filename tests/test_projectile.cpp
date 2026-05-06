#include "doctest.h"
#include "world/Projectile.hpp"
#include "world/Enemy.hpp"
#include "world/Tower.hpp"

static std::vector<Vec2> make_test_path() {
    return {
        Vec2(0.0f, 0.0f),
        Vec2(100.0f, 0.0f),
        Vec2(200.0f, 0.0f)
    };
}

TEST_CASE("Projectile : etat initial") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 200.0f, 15.0f);

    CHECK(p.is_alive());
    CHECK(p.position().x == doctest::Approx(100.0f));
    CHECK(p.position().y == doctest::Approx(0.0f));
}

TEST_CASE("Projectile : avance vers la cible") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    p.update(0.1f, enemies);

    CHECK(p.position().x == doctest::Approx(90.0f));
    CHECK(p.is_alive());
}

TEST_CASE("Projectile : impact applique les degats") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();
    const float hp_before = e->hp();

    Projectile p({0.0f, 0.0f}, e, 200.0f, 30.0f);
    p.update(0.016f, enemies);

    CHECK(e->hp() == doctest::Approx(hp_before - 30.0f));
    CHECK_FALSE(p.is_alive());
}

TEST_CASE("Projectile : meurt si la cible disparait de la liste") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    enemies.clear();

    p.update(0.1f, enemies);
    CHECK_FALSE(p.is_alive());
}

TEST_CASE("Projectile : meurt si la cible est morte") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.front()->take_damage(1000.0f);

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    p.update(0.1f, enemies);

    CHECK_FALSE(p.is_alive());
}

TEST_CASE("Projectile : meurt si la cible a atteint la sortie") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.front()->update(10.0f);

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    p.update(0.1f, enemies);

    CHECK_FALSE(p.is_alive());
}

TEST_CASE("SlowProjectile : applique degats et ralentissement") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();
    const float hp_before = e->hp();

    SlowProjectile p({0.0f, 0.0f}, e, 200.0f, 10.0f, 0.5f, 2.0f);
    p.update(0.016f, enemies);

    CHECK(e->hp() == doctest::Approx(hp_before - 10.0f));
    CHECK_FALSE(p.is_alive());

    e->update(1.0f);
    CHECK(e->position().x == doctest::Approx(40.0f));
}

// ── Tests XP via projectile ──────────────────────────────────────────────────

TEST_CASE("Projectile : credite XP a l'origine quand le hit tue l'ennemi") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();

    Basic origin({0.0f, 0.0f});
    REQUIRE(origin.xp() == 0);

    Projectile p({0.0f, 0.0f}, e, 200.0f, 200.0f, &origin);
    p.update(0.016f, enemies);

    CHECK_FALSE(e->is_alive());
    CHECK(origin.xp() == 1);
}

TEST_CASE("Projectile : pas d'XP si le hit ne tue pas") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();

    Basic origin({0.0f, 0.0f});
    Projectile p({0.0f, 0.0f}, e, 200.0f, 10.0f, &origin);
    p.update(0.016f, enemies);

    CHECK(e->is_alive());
    CHECK(origin.xp() == 0);
}

TEST_CASE("Projectile : origin nullptr — kill sans crash") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();

    Projectile p({0.0f, 0.0f}, e, 200.0f, 200.0f);   // origin = nullptr par defaut
    p.update(0.016f, enemies);

    CHECK_FALSE(e->is_alive());
    // test de non-crash uniquement
}

TEST_CASE("SlowProjectile : credite XP a l'origine en cas de kill") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();

    Freezing origin({0.0f, 0.0f});
    SlowProjectile p({0.0f, 0.0f}, e, 200.0f, 200.0f, 0.5f, 2.0f, &origin);
    p.update(0.016f, enemies);

    CHECK_FALSE(e->is_alive());
    CHECK(origin.xp() == 1);
}

// ── Tests AoeProjectile ──────────────────────────────────────────────────────

TEST_CASE("AoeProjectile : touche les ennemis dans le rayon") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    // deux ennemis au meme point de depart (distance = 0, donc dans le rayon)
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* primary = enemies[0].get();
    Enemy* other   = enemies[1].get();

    const float hp_before = other->hp();
    AoeProjectile p({0.0f, 0.0f}, primary, 200.0f, 30.0f, 50.0f);
    p.update(0.016f, enemies);

    CHECK(primary->hp() < 100.0f);
    CHECK(other->hp()   < hp_before);   // splash
    CHECK_FALSE(p.is_alive());
}

TEST_CASE("AoeProjectile : ennemis hors rayon non affectes") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* primary = enemies[0].get();
    Enemy* other   = enemies[1].get();

    // faire avancer 'other' loin (80 px > rayon 50)
    other->update(1.0f);
    REQUIRE(other->position().x > 50.0f);

    const float hp_before = other->hp();
    AoeProjectile p({0.0f, 0.0f}, primary, 200.0f, 30.0f, 50.0f);
    p.update(0.016f, enemies);

    CHECK(primary->hp() < 100.0f);
    CHECK(other->hp() == doctest::Approx(hp_before));   // hors rayon, non touche
}

TEST_CASE("AoeProjectile : credite XP pour chaque kill splash") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.push_back(std::make_unique<Regular>(path));

    Cannon origin({0.0f, 0.0f});
    // damage assez gros pour tuer les deux (Regular = 100 HP)
    AoeProjectile p({0.0f, 0.0f}, enemies[0].get(), 200.0f, 200.0f, 50.0f, &origin);
    p.update(0.016f, enemies);

    CHECK_FALSE(enemies[0]->is_alive());
    CHECK_FALSE(enemies[1]->is_alive());
    CHECK(origin.xp() == 2);   // 1 kill primaire + 1 kill splash
}

// ── Tests PenetrationProjectile ──────────────────────────────────────────────

TEST_CASE("PenetrationProjectile : touche la cible primaire") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies[0].get();

    PenetrationProjectile p({-50.0f, 0.0f}, e, 300.0f, 30.0f, 0);
    for (int i = 0; i < 120; ++i) {
        p.update(0.05f, enemies);
        if (!p.is_alive()) break;
    }
    CHECK(e->hp() < 100.0f);
}

TEST_CASE("PenetrationProjectile : traverse un ennemi additionnel") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));   // e1 a (0,0)
    enemies.push_back(std::make_unique<Regular>(path));   // e2 a (0,0) aussi
    // faire avancer e2 de 40 px en avant de la trajectoire
    enemies[1]->update(0.5f);
    REQUIRE(enemies[1]->position().x > enemies[0]->position().x);

    Enemy* e1 = enemies[0].get();
    Enemy* e2 = enemies[1].get();

    // projectile vient de la gauche, vise e1, penetration=1 -> touche e2 ensuite
    PenetrationProjectile p({-50.0f, 0.0f}, e1, 300.0f, 30.0f, 1);
    for (int i = 0; i < 200; ++i) {
        p.update(0.05f, enemies);
        if (!p.is_alive()) break;
    }
    CHECK(e1->hp() < 100.0f);
    CHECK(e2->hp() < 100.0f);
}
