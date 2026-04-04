#include "doctest.h"
#include "Vec2.hpp"

TEST_CASE("Vec2 construction par defaut") {
    Vec2 v;
    CHECK(v.x == 0.0f);
    CHECK(v.y == 0.0f);
}

TEST_CASE("Vec2 construction avec valeurs") {
    Vec2 v(3.0f, 4.0f);
    CHECK(v.x == 3.0f);
    CHECK(v.y == 4.0f);
}

TEST_CASE("Vec2 addition") {
    Vec2 a(1.0f, 2.0f);
    Vec2 b(3.0f, 4.0f);
    Vec2 c = a + b;
    CHECK(c.x == doctest::Approx(4.0f));
    CHECK(c.y == doctest::Approx(6.0f));
}

TEST_CASE("Vec2 soustraction") {
    Vec2 a(5.0f, 7.0f);
    Vec2 b(2.0f, 3.0f);
    Vec2 r = a - b;
    CHECK(r.x == doctest::Approx(3.0f));
    CHECK(r.y == doctest::Approx(4.0f));
}

TEST_CASE("Vec2 multiplication scalaire") {
    Vec2 v(2.0f, 3.0f);
    Vec2 r1 = v * 2.0f;
    CHECK(r1.x == doctest::Approx(4.0f));
    CHECK(r1.y == doctest::Approx(6.0f));
    Vec2 r2 = 2.0f * v;  // commutativite
    CHECK(r2.x == doctest::Approx(4.0f));
    CHECK(r2.y == doctest::Approx(6.0f));
}

TEST_CASE("Vec2 length") {
    Vec2 v(3.0f, 4.0f);
    CHECK(v.length() == doctest::Approx(5.0f));
}

TEST_CASE("Vec2 length_squared") {
    Vec2 v(3.0f, 4.0f);
    CHECK(v.length_squared() == doctest::Approx(25.0f));
}

TEST_CASE("Vec2 normalized") {
    Vec2 v(3.0f, 4.0f);
    Vec2 n = v.normalized();
    CHECK(n.length() == doctest::Approx(1.0f));
    CHECK(n.x == doctest::Approx(0.6f));
    CHECK(n.y == doctest::Approx(0.8f));
}

TEST_CASE("Vec2 normalized vecteur nul") {
    Vec2 v(0.0f, 0.0f);
    Vec2 n = v.normalized();
    CHECK(n.x == doctest::Approx(0.0f));
    CHECK(n.y == doctest::Approx(0.0f));
}

TEST_CASE("Vec2 distance_to") {
    Vec2 a(0.0f, 0.0f);
    Vec2 b(3.0f, 4.0f);
    CHECK(a.distance_to(b) == doctest::Approx(5.0f));
}

TEST_CASE("Vec2 distance_squared_to") {
    Vec2 a(0.0f, 0.0f);
    Vec2 b(3.0f, 4.0f);
    CHECK(a.distance_squared_to(b) == doctest::Approx(25.0f));
}

TEST_CASE("Vec2 angle") {
    Vec2 right(1.0f, 0.0f);
    CHECK(right.angle() == doctest::Approx(0.0f));

    Vec2 up(0.0f, 1.0f);
    CHECK(up.angle() == doctest::Approx(M_PI / 2.0f));
}

TEST_CASE("Vec2 operateurs composes") {
    Vec2 v(1.0f, 2.0f);
    v += Vec2(3.0f, 4.0f);
    CHECK(v.x == doctest::Approx(4.0f));
    CHECK(v.y == doctest::Approx(6.0f));

    v -= Vec2(1.0f, 1.0f);
    CHECK(v.x == doctest::Approx(3.0f));
    CHECK(v.y == doctest::Approx(5.0f));

    v *= 2.0f;
    CHECK(v.x == doctest::Approx(6.0f));
    CHECK(v.y == doctest::Approx(10.0f));
}
