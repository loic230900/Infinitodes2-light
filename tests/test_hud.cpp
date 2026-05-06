#include "doctest.h"
#include "render/HUD.hpp"

// TTF_Init est deja appele par le TTFGuard statique de test_font.cpp
// (meme binaire de test, tous les static initializers tournent avant main)

namespace {
constexpr const char* FONT = "assets/fonts/DejaVuSans.ttf";
} // namespace

TEST_CASE("HUD : push_notification ajoute une entree") {
    HUD hud(FONT);
    CHECK(hud.notification_count() == 0);
    hud.push_notification("test");
    CHECK(hud.notification_count() == 1);
    hud.push_notification("test2");
    CHECK(hud.notification_count() == 2);
}

TEST_CASE("HUD : MAX_NOTIFICATIONS respecte, la plus vieille est ejectee (FIFO)") {
    HUD hud(FONT);
    for (std::size_t i = 0; i < HUD::MAX_NOTIFICATIONS + 2; ++i)
        hud.push_notification("msg");
    CHECK(hud.notification_count() == HUD::MAX_NOTIFICATIONS);
}

TEST_CASE("HUD : update decremente les timers et supprime les expirees") {
    HUD hud(FONT);
    hud.push_notification("courte", 1.0f);
    hud.push_notification("longue", 5.0f);
    hud.update(1.5f);   // courte: 1.0 - 1.5 = -0.5 <= 0 -> expiree ; longue reste
    CHECK(hud.notification_count() == 1);
}

TEST_CASE("HUD : update vide la queue quand toutes expirent") {
    HUD hud(FONT);
    hud.push_notification("msg", 2.0f);
    hud.update(3.0f);
    CHECK(hud.notification_count() == 0);
}

TEST_CASE("HUD : notification ne s'expire pas avant sa duree") {
    HUD hud(FONT);
    hud.push_notification("msg", 3.0f);
    hud.update(2.9f);
    CHECK(hud.notification_count() == 1);
    hud.update(0.2f);   // cumul depasse 3.0 -> expiree
    CHECK(hud.notification_count() == 0);
}
