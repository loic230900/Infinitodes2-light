#include "doctest.h"
#include "render/Font.hpp"
#include <SDL2/SDL_ttf.h>
#include <stdexcept>

namespace {

// init TTF une seule fois pour tous les tests du fichier, cleanup en fin de process
// TTF_Quit est idempotent et sans effet si aucun font n'est ouvert
struct TTFGuard {
    TTFGuard()  { TTF_Init(); }
    ~TTFGuard() { TTF_Quit(); }
};
static TTFGuard ttf_guard;

} // namespace

TEST_CASE("Font : fichier introuvable leve une exception") {
    CHECK_THROWS_AS(Font("fichier_inexistant.ttf", 14), std::runtime_error);
}

TEST_CASE("Font : chargement d'une police valide") {
    Font f("assets/fonts/DejaVuSans.ttf", 14);
    CHECK(f.get() != nullptr);
    CHECK(f.point_size() == 14);
}

TEST_CASE("Font : taille differente memorisee") {
    Font small("assets/fonts/DejaVuSans.ttf", 10);
    Font big  ("assets/fonts/DejaVuSans.ttf", 28);
    CHECK(small.point_size() == 10);
    CHECK(big.point_size()   == 28);
}
