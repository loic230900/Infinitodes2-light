#include "doctest.h"
#include "render/TextureManager.hpp"
#include "render/Renderer.hpp"
#include "render/Window.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdexcept>

namespace {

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

constexpr const char* VALID_PNG_A = "assets/sprites/tower_basic.png";
constexpr const char* VALID_PNG_B = "assets/sprites/tower_sniper.png";

} // namespace

TEST_CASE("TextureManager : cache vide au demarrage") {
    TextureManager mgr;
    CHECK(mgr.size() == 0);
}

TEST_CASE("TextureManager : cache hit renvoie le meme shared_ptr") {
    Window w("test", 64, 64);
    Renderer r(w);
    TextureManager mgr;

    auto a = mgr.load(r, VALID_PNG_A);
    auto b = mgr.load(r, VALID_PNG_A);   // meme chemin : cache hit

    REQUIRE(a.get() != nullptr);
    REQUIRE(b.get() != nullptr);
    CHECK(a.get() == b.get());           // meme objet Texture
    CHECK(mgr.size() == 1);              // une seule entree en cache
    CHECK(a.use_count() >= 3);           // a + b + cache interne
}

TEST_CASE("TextureManager : deux chemins distincts donnent deux entrees") {
    Window w("test", 64, 64);
    Renderer r(w);
    TextureManager mgr;

    auto a = mgr.load(r, VALID_PNG_A);
    auto b = mgr.load(r, VALID_PNG_B);

    REQUIRE(a.get() != nullptr);
    REQUIRE(b.get() != nullptr);
    CHECK(a.get() != b.get());
    CHECK(mgr.size() == 2);
}

TEST_CASE("TextureManager : chemin invalide propage l'exception, cache inchange") {
    Window w("test", 64, 64);
    Renderer r(w);
    TextureManager mgr;

    CHECK_THROWS_AS(mgr.load(r, "fichier_inexistant.png"), std::runtime_error);
    CHECK(mgr.size() == 0);
}
