#include "doctest.h"
#include "Projectile.hpp"
#include "Enemy.hpp"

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

    // cible a (0, 0), projectile a (100, 0), vitesse 100 px/s
    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    p.update(0.1f, enemies);

    // doit s'etre rapproche : 100 * 0.1 = 10 px (de 100 vers 0)
    CHECK(p.position().x == doctest::Approx(90.0f));
    CHECK(p.is_alive());
}

TEST_CASE("Projectile : impact applique les degats") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    Enemy* e = enemies.front().get();
    const float hp_before = e->hp();

    // projectile en contact immediat (dans HIT_RADIUS)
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

    // simuler un nettoyage externe
    enemies.clear();

    p.update(0.1f, enemies);
    CHECK_FALSE(p.is_alive());
}

TEST_CASE("Projectile : meurt si la cible est morte") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.front()->take_damage(1000.0f);   // tue l'ennemi

    Projectile p({100.0f, 0.0f}, enemies.front().get(), 100.0f, 15.0f);
    p.update(0.1f, enemies);

    CHECK_FALSE(p.is_alive());
}

TEST_CASE("Projectile : meurt si la cible a atteint la sortie") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.front()->update(10.0f);   // large depassement : sortie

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

    // degats appliques
    CHECK(e->hp() == doctest::Approx(hp_before - 10.0f));
    CHECK_FALSE(p.is_alive());

    // ralentissement actif : Regular a 80 px/s * 0.5 = 40 px sur 1s
    e->update(1.0f);
    CHECK(e->position().x == doctest::Approx(40.0f));
}
