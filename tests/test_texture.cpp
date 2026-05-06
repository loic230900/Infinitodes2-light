#include "doctest.h"
#include "render/Texture.hpp"
#include "render/Renderer.hpp"
#include "render/Window.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdexcept>

namespace {

// init SDL video + SDL_image une fois pour tous les tests du fichier.
// Necessite un vrai display: Renderer demande SDL_RENDERER_ACCELERATED,
// incompatible avec SDL_VIDEODRIVER=dummy.
struct SDLImageGuard {
    SDLImageGuard() {
        SDL_Init(SDL_INIT_VIDEO);
        IMG_Init(IMG_INIT_PNG);
    }
    ~SDLImageGuard() {
        IMG_Quit();
        SDL_Quit();
    }
};
static SDLImageGuard img_guard;

// un png valide quelconque du projet pour les cas "charge reussie".
// A remplacer par le vrai chemin d'un sprite existant.
constexpr const char* VALID_PNG = "assets/sprites/tower_basic.png";

} // namespace

TEST_CASE("Texture : chemin invalide leve une exception") {
    Window w("test", 64, 64);
    Renderer r(w);
    CHECK_THROWS_AS(Texture(r, "fichier_inexistant.png"), std::runtime_error);
}

TEST_CASE("Texture : chargement d'une image valide") {
    Window w("test", 64, 64);
    Renderer r(w);
    Texture t(r, VALID_PNG);
    CHECK(t.get() != nullptr);
    CHECK(t.width()  > 0);
    CHECK(t.height() > 0);
}

TEST_CASE("Texture : non copiable") {
    // verification a la compilation : pas d'assertion runtime necessaire
    static_assert(!std::is_copy_constructible_v<Texture>,
                  "Texture doit etre non copiable");
    static_assert(!std::is_copy_assignable_v<Texture>,
                  "Texture doit etre non copiable");
}
