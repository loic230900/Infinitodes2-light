#include "doctest.h"
#include "world/Modifier.hpp"
#include "world/Tower.hpp"
#include <vector>
#include <memory>


TEST_CASE("Modifier : DamageBoost applique +25% degats uniquement") {
    DamageBoost m({0.0f, 0.0f});
    float d = 1.0f, r = 1.0f, a = 1.0f;
    m.apply(d, r, a);
    CHECK(d == doctest::Approx(1.25f));
    CHECK(r == doctest::Approx(1.0f));
    CHECK(a == doctest::Approx(1.0f));
}

TEST_CASE("Modifier : RangeBoost applique +20% portee uniquement") {
    RangeBoost m({0.0f, 0.0f});
    float d = 1.0f, r = 1.0f, a = 1.0f;
    m.apply(d, r, a);
    CHECK(d == doctest::Approx(1.0f));
    CHECK(r == doctest::Approx(1.20f));
    CHECK(a == doctest::Approx(1.0f));
}

TEST_CASE("Modifier : AttackSpeedBoost applique +20% cadence uniquement") {
    AttackSpeedBoost m({0.0f, 0.0f});
    float d = 1.0f, r = 1.0f, a = 1.0f;
    m.apply(d, r, a);
    CHECK(d == doctest::Approx(1.0f));
    CHECK(r == doctest::Approx(1.0f));
    CHECK(a == doctest::Approx(1.20f));
}

TEST_CASE("Modifier : deux DamageBoosts se composent multiplicativement") {
    DamageBoost m1({0.0f, 0.0f});
    DamageBoost m2({50.0f, 0.0f});
    float d = 1.0f, r = 1.0f, a = 1.0f;
    m1.apply(d, r, a);
    m2.apply(d, r, a);
    CHECK(d == doctest::Approx(1.25f * 1.25f));
}



TEST_CASE("Modifier : affects() vrai si tour dans le rayon") {
    DamageBoost m({0.0f, 0.0f});
    Basic tower({50.0f, 0.0f});   // distance = 50 < RADIUS(96)
    CHECK(m.affects(tower));
}

TEST_CASE("Modifier : affects() faux si tour hors rayon") {
    DamageBoost m({0.0f, 0.0f});
    Basic tower({200.0f, 0.0f});  // distance = 200 > RADIUS(96)
    CHECK_FALSE(m.affects(tower));
}

TEST_CASE("Modifier : affects() faux a exactement RADIUS + 1") {
    DamageBoost m({0.0f, 0.0f});
    Basic tower({Modifier::RADIUS + 1.0f, 0.0f});
    CHECK_FALSE(m.affects(tower));
}


TEST_CASE("Modifier : create retourne le bon type derive") {
    auto m = Modifier::create(ModifierType::Range, {0.0f, 0.0f});
    REQUIRE(m != nullptr);
    CHECK(m->type() == ModifierType::Range);
    CHECK(dynamic_cast<RangeBoost*>(m.get()) != nullptr);
}

TEST_CASE("Modifier : cost_of coherent entre les trois types") {
    CHECK(Modifier::cost_of(ModifierType::Damage)      == 60);
    CHECK(Modifier::cost_of(ModifierType::Range)       == 50);
    CHECK(Modifier::cost_of(ModifierType::AttackSpeed) == 70);
}
    

TEST_CASE("Tower : effective_stats sans modificateur == stats()") {
    Basic tower({100.0f, 100.0f});
    // refresh sans modificateurs
    std::vector<std::unique_ptr<Modifier>> empty;
    tower.refresh_modifiers(empty);
    const TowerStats raw = tower.stats();
    const TowerStats eff = tower.effective_stats();
    CHECK(eff.damage       == doctest::Approx(raw.damage));
    CHECK(eff.range        == doctest::Approx(raw.range));
    CHECK(eff.attack_speed == doctest::Approx(raw.attack_speed));
}

TEST_CASE("Tower : effective_stats booste par DamageBoost adjacent") {
    Basic tower({100.0f, 100.0f});
    std::vector<std::unique_ptr<Modifier>> mods;
    mods.push_back(std::make_unique<DamageBoost>(Vec2{100.0f, 100.0f}));
    tower.refresh_modifiers(mods);
    CHECK(tower.effective_stats().damage ==
          doctest::Approx(tower.stats().damage * 1.25f));
    CHECK(tower.effective_stats().range ==
          doctest::Approx(tower.stats().range));       // inchange
}

TEST_CASE("Tower : effective_stats non affecte par modificateur hors rayon") {
    Basic tower({100.0f, 100.0f});
    std::vector<std::unique_ptr<Modifier>> mods;
    // modificateur a 500 px : tres loin
    mods.push_back(std::make_unique<DamageBoost>(Vec2{600.0f, 100.0f}));
    tower.refresh_modifiers(mods);
    CHECK(tower.effective_stats().damage ==
          doctest::Approx(tower.stats().damage));
}

TEST_CASE("Tower : cumul de deux modificateurs differents") {
    Basic tower({100.0f, 100.0f});
    std::vector<std::unique_ptr<Modifier>> mods;
    mods.push_back(std::make_unique<DamageBoost>(Vec2{100.0f, 100.0f}));
    mods.push_back(std::make_unique<RangeBoost>(Vec2{100.0f, 100.0f}));
    tower.refresh_modifiers(mods);
    CHECK(tower.effective_stats().damage ==
          doctest::Approx(tower.stats().damage * 1.25f));
    CHECK(tower.effective_stats().range ==
          doctest::Approx(tower.stats().range * 1.20f));
}

TEST_CASE("Tower : refresh remet les multiplicateurs a 1.0 si liste vide") {
    Basic tower({100.0f, 100.0f});
    std::vector<std::unique_ptr<Modifier>> mods;
    mods.push_back(std::make_unique<DamageBoost>(Vec2{100.0f, 100.0f}));
    tower.refresh_modifiers(mods);
    // verifie que le boost est actif
    CHECK(tower.effective_stats().damage >
          tower.stats().damage + 0.1f);

    // refresh sans modificateurs : retour aux stats brutes
    std::vector<std::unique_ptr<Modifier>> empty;
    tower.refresh_modifiers(empty);
    CHECK(tower.effective_stats().damage ==
          doctest::Approx(tower.stats().damage));
}

TEST_CASE("Tower : next_level_effective_stats compose upgrade et modificateur") {
    Basic tower({100.0f, 100.0f});
    std::vector<std::unique_ptr<Modifier>> mods;
    mods.push_back(std::make_unique<AttackSpeedBoost>(Vec2{100.0f, 100.0f}));
    tower.refresh_modifiers(mods);

    const TowerStats nx = tower.next_level_effective_stats();
    // apres upgrade : attack_speed *= UPGRADE_ATTACK_SPEED_MULT(1.10), puis *= 1.20
    CHECK(nx.attack_speed ==
          doctest::Approx(tower.stats().attack_speed * 1.10f * 1.20f));
}

TEST_CASE("Tower : next_level_effective_stats == effective_stats si niveau max") {
    Basic tower({100.0f, 100.0f});
    // monte au niveau max
    while (tower.can_upgrade()) {
        tower.upgrade();
    }
    std::vector<std::unique_ptr<Modifier>> mods;
    mods.push_back(std::make_unique<DamageBoost>(Vec2{100.0f, 100.0f}));
    tower.refresh_modifiers(mods);

    CHECK(tower.next_level_effective_stats().damage ==
          doctest::Approx(tower.effective_stats().damage));
}
