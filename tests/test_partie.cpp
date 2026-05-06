#include "doctest.h"
#include "world/Partie.hpp"
#include "world/Tower.hpp"
#include "world/Modifier.hpp"

namespace {
constexpr const char* MAP = "assets/maps/map.txt";
} // namespace

TEST_CASE("Partie : etat initial apres start()") {
    Partie p({MAP}, 1000, 30);
    p.start();
    CHECK(p.money()  == 1000);
    CHECK(p.lives()  == 30);
    CHECK(p.state()  == Partie::State::Playing);
    CHECK(p.paused() == false);
    CHECK(p.has_next_level() == false);
    CHECK(p.towers().empty());
    CHECK(p.enemies().empty());
    CHECK(p.projectiles().empty());
    CHECK(p.modifiers().empty());
    CHECK(p.placing_modifier().has_value() == false);
    CHECK(p.selected_spot_index() == 0);
}

TEST_CASE("Partie : try_place_tower debite l'argent et ajoute la tour") {
    Partie p({MAP}, 1000, 30);
    p.start();
    REQUIRE(!p.map().tower_spots().empty());

    const int cost = Tower::cost_of(TowerType::Basic);
    p.try_place_tower(TowerType::Basic);

    CHECK(p.towers().size() == 1);
    CHECK(p.money()         == 1000 - cost);
}

TEST_CASE("Partie : try_place_tower refuse si argent insuffisant") {
    Partie p({MAP}, 0, 30);
    p.start();
    p.try_place_tower(TowerType::Basic);
    CHECK(p.towers().empty());
    CHECK(p.money() == 0);
}

TEST_CASE("Partie : try_place_tower refuse si spot occupe") {
    Partie p({MAP}, 10000, 30);
    p.start();
    p.try_place_tower(TowerType::Basic);
    REQUIRE(p.towers().size() == 1);
    p.try_place_tower(TowerType::Sniper);
    CHECK(p.towers().size() == 1);
}

TEST_CASE("Partie : toggle_pause bascule paused()") {
    Partie p({MAP}, 1000, 30);
    p.start();
    CHECK_FALSE(p.paused());
    p.toggle_pause();
    CHECK(p.paused());
    p.toggle_pause();
    CHECK_FALSE(p.paused());
}

TEST_CASE("Partie : update no-op si paused") {
    Partie p({MAP}, 1000, 30);
    p.start();
    p.toggle_pause();
    p.update(1.0f);
    CHECK(p.enemies().empty());
}

TEST_CASE("Partie : try_restart_current remet money/lives au depart") {
    Partie p({MAP}, 500, 10);
    p.start();
    p.try_place_tower(TowerType::Basic);
    REQUIRE(p.money() < 500);
    p.try_restart_current();
    CHECK(p.money() == 500);
    CHECK(p.lives() == 10);
    CHECK(p.towers().empty());
}

TEST_CASE("Partie : try_load_next_level no-op s'il n'y en a pas") {
    Partie p({MAP}, 1000, 30);
    p.start();
    REQUIRE_FALSE(p.has_next_level());
    p.try_load_next_level();
    CHECK(p.state() == Partie::State::Playing);
}

TEST_CASE("Partie : selection cyclique des spots") {
    Partie p({MAP}, 1000, 30);
    p.start();
    const std::size_t n = p.map().tower_spots().size();
    REQUIRE(n >= 2);
    CHECK(p.selected_spot_index() == 0);
    p.select_next_spot(); CHECK(p.selected_spot_index() == 1);
    p.select_prev_spot(); CHECK(p.selected_spot_index() == 0);
    p.select_prev_spot(); CHECK(p.selected_spot_index() == n - 1);
}

TEST_CASE("Partie : notification_hook recoit les messages d'action") {
    Partie p({MAP}, 1000, 30);
    std::vector<std::string> msgs;
    p.set_notification_hook([&msgs](const std::string& s) { msgs.push_back(s); });
    p.start();
    p.try_place_tower(TowerType::Basic);
    CHECK_FALSE(msgs.empty());
    CHECK(msgs.back().find("Tour placee") != std::string::npos);
}
