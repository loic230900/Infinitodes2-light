#include "doctest.h"
#include "world/EntityList.hpp"

#include <memory>

namespace {

struct Dummy {
    explicit Dummy(int v) : value(v) {}
    int  value;
    bool alive = true;
};

// Compteur d'instances vivantes : sert a verifier que erase_if
// libere bien les unique_ptr (pas de fuite).
struct Counted {
    static int alive_count;
    Counted()  { ++alive_count; }
    ~Counted() { --alive_count; }
};
int Counted::alive_count = 0;

} // namespace

TEST_CASE("EntityList : etat initial vide") {
    EntityList<Dummy> list;
    CHECK(list.empty());
    CHECK(list.size() == 0);
}

TEST_CASE("EntityList : add augmente la taille") {
    EntityList<Dummy> list;
    list.add(std::make_unique<Dummy>(1));
    list.add(std::make_unique<Dummy>(2));
    CHECK_FALSE(list.empty());
    CHECK(list.size() == 2);
}

TEST_CASE("EntityList : erase_if supprime ceux qui matchent") {
    EntityList<Dummy> list;
    for (int i = 0; i < 5; ++i) list.add(std::make_unique<Dummy>(i));

    const std::size_t removed = list.erase_if(
        [](const Dummy& d) { return d.value % 2 == 0; });

    CHECK(removed == 3);              // 0, 2, 4
    CHECK(list.size() == 2);          // 1, 3
}

TEST_CASE("EntityList : erase_if preserve l'ordre des survivants") {
    EntityList<Dummy> list;
    list.add(std::make_unique<Dummy>(10));
    list.add(std::make_unique<Dummy>(20));
    list.add(std::make_unique<Dummy>(30));
    list.add(std::make_unique<Dummy>(40));

    list.erase_if([](const Dummy& d) { return d.value == 20; });

    REQUIRE(list.size() == 3);
    auto it = list.begin();
    CHECK((*it++)->value == 10);
    CHECK((*it++)->value == 30);
    CHECK((*it++)->value == 40);
}

TEST_CASE("EntityList : erase_if libere bien les unique_ptr") {
    Counted::alive_count = 0;
    EntityList<Counted> list;
    for (int i = 0; i < 4; ++i) list.add(std::make_unique<Counted>());
    REQUIRE(Counted::alive_count == 4);

    list.erase_if([](const Counted&) { return true; });

    CHECK(list.empty());
    CHECK(Counted::alive_count == 0);
}

TEST_CASE("EntityList : iteration range-for") {
    EntityList<Dummy> list;
    list.add(std::make_unique<Dummy>(10));
    list.add(std::make_unique<Dummy>(20));
    list.add(std::make_unique<Dummy>(30));

    int sum = 0;
    for (const auto& e : list) sum += e->value;
    CHECK(sum == 60);
}

TEST_CASE("EntityList : clear vide tout") {
    EntityList<Dummy> list;
    list.add(std::make_unique<Dummy>(1));
    list.add(std::make_unique<Dummy>(2));
    list.clear();
    CHECK(list.empty());
    CHECK(list.size() == 0);
}

TEST_CASE("EntityList : front/back exposent les extremites") {
    EntityList<Dummy> list;
    list.add(std::make_unique<Dummy>(42));
    list.add(std::make_unique<Dummy>(99));
    CHECK(list.front().value == 42);
    CHECK(list.back().value == 99);
}
