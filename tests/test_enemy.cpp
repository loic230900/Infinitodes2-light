#include "doctest.h"
#include "world/Enemy.hpp"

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

TEST_CASE("Enemy : orientation initiale horizontale depuis path") {
    auto path = make_test_path();  // (0,0) -> (100,0) -> (200,0)
    Regular enemy(path);

    // direction initiale : (100,0) - (0,0) = (100,0), atan2(0,100) = 0
    CHECK(enemy.facing_angle() == doctest::Approx(0.0f));
}

TEST_CASE("Enemy : orientation verticale vers le bas") {
    const std::vector<Vec2> path = {Vec2(0.0f, 0.0f), Vec2(0.0f, 100.0f)};
    Regular enemy(path);

    // direction (0,100), atan2(100, 0) = +PI/2 (repere SDL, y vers le bas)
    CHECK(enemy.facing_angle() == doctest::Approx(1.5707963f));
}

TEST_CASE("Enemy : orientation mise a jour au passage d'un waypoint") {
    // L-path : droite puis bas
    const std::vector<Vec2> path = {
        Vec2(0.0f, 0.0f), Vec2(100.0f, 0.0f), Vec2(100.0f, 100.0f)
    };
    Fast enemy(path);  // speed = 150 px/s

    // facing initial : horizontal droite (0 rad)
    CHECK(enemy.facing_angle() == doctest::Approx(0.0f));

    // 1s a 150 px/s : atteint (100,0) apres 100px, avance de 50 px vers (100,100)
    // position finale (100,50), direction (0,50), atan2(50,0) = +PI/2
    enemy.update(1.0f);

    CHECK(enemy.position().x == doctest::Approx(100.0f));
    CHECK(enemy.position().y == doctest::Approx(50.0f));
    CHECK(enemy.facing_angle() == doctest::Approx(1.5707963f));
}

TEST_CASE("Enemy : orientation figee a la sortie") {
    auto path = make_test_path();  // horizontal, 200px au total
    Regular enemy(path);

    enemy.update(5.0f);  // largement plus que necessaire
    REQUIRE(enemy.has_reached_exit());

    const float last_facing = enemy.facing_angle();

    // update apres sortie : facing_angle_ ne doit plus bouger (early return)
    enemy.update(1.0f);
    CHECK(enemy.facing_angle() == doctest::Approx(last_facing));
}

TEST_CASE("Enemy : Jet immune au Freezing") {
    // Path vertical de 1000 px : largement assez pour que Jet (200 px/s)
    // ne touche pas le bord en 1s, evite les conditions de bord de l'update.
    const std::vector<Vec2> path = {Vec2(0.0f, 0.0f), Vec2(0.0f, 1000.0f)};
    Jet jet(path);

    // A 10% de vitesse, Jet aurait parcouru 20 px. A vitesse pleine : 200 px.
    jet.apply_slow(0.1f, 2.0f);
    jet.update(1.0f);

    CHECK(jet.position().y == doctest::Approx(200.0f));
}

TEST_CASE("Enemy : Heli reste ralenti par le Freezing") {
    // Garde-fou : l'immunite est propre au Jet, pas a tous les volants.
    const std::vector<Vec2> path = {Vec2(0.0f, 0.0f), Vec2(0.0f, 1000.0f)};
    Heli heli(path);

    heli.apply_slow(0.1f, 2.0f);
    heli.update(1.0f);

    // Heli speed = 100 px/s, ralenti a 10% -> 10 px apres 1s.
    CHECK(heli.position().y == doctest::Approx(10.0f));
}

// ── Tests base_stats_of (bestiaire HUD) ──────────────────────────────────────

TEST_CASE("Enemy : base_stats_of Regular") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Regular);
    CHECK(s.hp     == doctest::Approx(100.0f));
    CHECK(s.speed  == doctest::Approx( 80.0f));
    CHECK(s.reward == 10);
    CHECK_FALSE(s.flying);
}

TEST_CASE("Enemy : base_stats_of Fast") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Fast);
    CHECK(s.hp     == doctest::Approx( 60.0f));
    CHECK(s.speed  == doctest::Approx(150.0f));
    CHECK(s.reward == 12);
    CHECK_FALSE(s.flying);
}

TEST_CASE("Enemy : base_stats_of Strong") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Strong);
    CHECK(s.hp     == doctest::Approx(250.0f));
    CHECK(s.speed  == doctest::Approx( 50.0f));
    CHECK(s.reward == 25);
    CHECK_FALSE(s.flying);
}

TEST_CASE("Enemy : base_stats_of Armored") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Armored);
    CHECK(s.hp     == doctest::Approx(180.0f));
    CHECK(s.speed  == doctest::Approx( 60.0f));
    CHECK(s.reward == 20);
    CHECK_FALSE(s.flying);
}

TEST_CASE("Enemy : base_stats_of Heli volant") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Heli);
    CHECK(s.hp     == doctest::Approx( 80.0f));
    CHECK(s.speed  == doctest::Approx(100.0f));
    CHECK(s.reward == 15);
    CHECK(s.flying);
}

TEST_CASE("Enemy : base_stats_of Jet volant") {
    const EnemyStats s = Enemy::base_stats_of(EnemyType::Jet);
    CHECK(s.hp     == doctest::Approx( 50.0f));
    CHECK(s.speed  == doctest::Approx(200.0f));
    CHECK(s.reward == 18);
    CHECK(s.flying);
}

TEST_CASE("Enemy : base_stats_of synchro avec instance fraiche") {
    // Garde-fou anti-drift : si un ctor derive diverge du switch base_stats_of,
    // ce test casse en premier et indique precisement le type fautif.
    auto path = make_test_path();
    Regular r(path);

    const EnemyStats s = Enemy::base_stats_of(EnemyType::Regular);
    CHECK(s.hp     == doctest::Approx(r.max_hp()));
    CHECK(s.reward == r.reward());
    CHECK(s.flying == r.is_flying());
}

TEST_CASE("Enemy : heal plafonne a max_hp") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.heal(50.0f);
    CHECK(enemy.hp() == doctest::Approx(100.0f));

    enemy.take_damage(30.0f);
    enemy.heal(1000.0f);
    CHECK(enemy.hp() == doctest::Approx(100.0f));
}

TEST_CASE("Enemy : heal ne ressuscite pas un mort") {
    auto path = make_test_path();
    Regular enemy(path);

    enemy.take_damage(200.0f);
    REQUIRE_FALSE(enemy.is_alive());
    enemy.heal(50.0f);
    CHECK(enemy.hp() == doctest::Approx(0.0f));
    CHECK_FALSE(enemy.is_alive());
}

TEST_CASE("Enemy : on_death par defaut ne spawne rien ni n'affecte voisins") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Regular>(path));
    enemies.push_back(std::make_unique<Fast>(path));

    enemies[0]->take_damage(200.0f);
    enemies[1]->take_damage(20.0f);
    const float fast_hp_before = enemies[1]->hp();

    std::vector<std::unique_ptr<Enemy>> spawn_out;
    enemies[0]->on_death(enemies, spawn_out);

    CHECK(spawn_out.empty());
    CHECK(enemies[1]->hp() == doctest::Approx(fast_hp_before));
}

TEST_CASE("Enemy : Strong::on_death -> 2 Regular a la position courante") {
    auto path = make_test_path();  // (0,0) -> (100,0) -> (200,0)
    Strong strong(path);
    strong.update(1.0f);  // speed 50 -> position (50, 0), waypoint 1
    strong.take_damage(1000.0f);
    REQUIRE_FALSE(strong.is_alive());

    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Enemy>> spawn_out;
    strong.on_death(enemies, spawn_out);

    REQUIRE(spawn_out.size() == 2);
    for (const auto& s : spawn_out) {
        CHECK(s->type() == EnemyType::Regular);
        CHECK(s->position().x == doctest::Approx(50.0f));
        CHECK(s->position().y == doctest::Approx(0.0f));
        CHECK(s->is_alive());
        CHECK(s->hp() == doctest::Approx(100.0f));
    }
}

TEST_CASE("Enemy : Strong split continue sur le path depuis le waypoint courant") {
    // Strong avance 2.5s a 50 px/s = 125 px -> position (125,0), waypoint 2
    auto path = make_test_path();
    Strong strong(path);
    strong.update(2.5f);
    strong.take_damage(1000.0f);

    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Enemy>> spawn_out;
    strong.on_death(enemies, spawn_out);
    REQUIRE(spawn_out.size() == 2);

    // Regular speed 80. 0.1s -> 8 px -> (133, 0), toujours en route.
    spawn_out[0]->update(0.1f);
    CHECK(spawn_out[0]->position().x == doctest::Approx(133.0f));
    CHECK_FALSE(spawn_out[0]->has_reached_exit());

    // 1s -> 80 px depuis (133). (125 a 200 = 75), atteint (200,0) puis sortie.
    spawn_out[0]->update(1.0f);
    CHECK(spawn_out[0]->has_reached_exit());
}

TEST_CASE("Enemy : Armored regen son hp au fil du temps") {
    auto path = make_test_path();
    Armored armored(path);

    armored.take_damage(80.0f);  // effectif 40 -> hp 140
    REQUIRE(armored.hp() == doctest::Approx(140.0f));

    armored.update(1.0f);  // regen 3 hp
    CHECK(armored.hp() == doctest::Approx(143.0f));
}

TEST_CASE("Enemy : Armored regen plafonne a max_hp") {
    auto path = make_test_path();
    Armored armored(path);

    armored.take_damage(10.0f);  // effectif 5 -> hp 175
    armored.update(5.0f);        // regen 40 demandes, plafonne a 180
    CHECK(armored.hp() == doctest::Approx(180.0f));
}

TEST_CASE("Enemy : Armored mort ne regen plus") {
    auto path = make_test_path();
    Armored armored(path);

    armored.take_damage(400.0f);  // effectif 200 > 180 -> mort
    REQUIRE_FALSE(armored.is_alive());
    armored.update(1.0f);
    CHECK(armored.hp() == doctest::Approx(0.0f));
    CHECK_FALSE(armored.is_alive());
}

TEST_CASE("Enemy : Heli::on_death soigne Heli/Jet voisins") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Heli>(path));  // mourant
    enemies.push_back(std::make_unique<Heli>(path));  // voisin Heli
    enemies.push_back(std::make_unique<Jet>(path));   // voisin Jet

    enemies[0]->take_damage(200.0f);  // mort
    enemies[1]->take_damage(40.0f);   // hp 40
    enemies[2]->take_damage(30.0f);   // hp 20

    REQUIRE_FALSE(enemies[0]->is_alive());

    std::vector<std::unique_ptr<Enemy>> spawn_out;
    enemies[0]->on_death(enemies, spawn_out);

    CHECK(enemies[1]->hp() == doctest::Approx(70.0f));   // 40 + 30
    CHECK(enemies[2]->hp() == doctest::Approx(50.0f));   // 20 + 30, plafonne a max 50
    CHECK(spawn_out.empty());
}

TEST_CASE("Enemy : Heli::on_death ignore les ennemis au sol") {
    auto path = make_test_path();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::make_unique<Heli>(path));
    enemies.push_back(std::make_unique<Regular>(path));

    enemies[0]->take_damage(200.0f);
    enemies[1]->take_damage(40.0f);
    const float reg_hp_before = enemies[1]->hp();

    std::vector<std::unique_ptr<Enemy>> spawn_out;
    enemies[0]->on_death(enemies, spawn_out);

    CHECK(enemies[1]->hp() == doctest::Approx(reg_hp_before));
}

TEST_CASE("Enemy : Heli::on_death ignore les voisins hors portee") {
    // path long : Heli a 300 px du mourant, au-dela du rayon 150 px
    const std::vector<Vec2> long_path = {
        Vec2(0.0f, 0.0f), Vec2(500.0f, 0.0f), Vec2(1000.0f, 0.0f)
    };
    auto dying = std::make_unique<Heli>(long_path);
    auto far   = std::make_unique<Heli>(long_path);

    far->update(3.0f);    // speed 100, 3s -> 300 px
    far->take_damage(40.0f);
    const float far_hp_before = far->hp();

    dying->take_damage(200.0f);
    REQUIRE_FALSE(dying->is_alive());
    REQUIRE(dying->position().distance_squared_to(far->position()) > 150.0f * 150.0f);

    Heli* raw = dying.get();
    std::vector<std::unique_ptr<Enemy>> enemies;
    enemies.push_back(std::move(dying));
    enemies.push_back(std::move(far));

    std::vector<std::unique_ptr<Enemy>> spawn_out;
    raw->on_death(enemies, spawn_out);

    CHECK(enemies[1]->hp() == doctest::Approx(far_hp_before));
}
