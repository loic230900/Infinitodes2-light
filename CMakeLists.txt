cmake_minimum_required(VERSION 3.16)
project(Infinitode2Light LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type)


find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)
find_package(SDL2_image REQUIRED)

set(GAME_SOURCES
    src/main.cpp

    src/loop/Game.cpp
    src/loop/PlayingScene.cpp
    src/loop/EndScene.cpp
    src/loop/EditorScene.cpp
    src/loop/Editor.cpp

    src/world/Partie.cpp
    src/world/Tower.cpp
    src/world/Enemy.cpp
    src/world/Projectile.cpp
    src/world/Wave.cpp
    src/world/Modifier.cpp
    src/world/Map.cpp

    src/render/Window.cpp
    src/render/Renderer.cpp
    src/render/Texture.cpp
    src/render/TextureManager.cpp
    src/render/SpriteRegistry.cpp
    src/render/Font.cpp
    src/render/HUD.cpp
    src/render/HudButton.cpp
    src/render/HudTopBar.cpp
    src/render/HudSidePanel.cpp
    src/render/HudBottomBar.cpp
    src/render/HudEndOverlay.cpp

    src/input/InputHandler.cpp
)

add_executable(infinitode ${GAME_SOURCES})

target_include_directories(infinitode PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(infinitode PRIVATE
    SDL2::SDL2
    SDL2_ttf::SDL2_ttf
    SDL2_image::SDL2_image     
)
enable_testing()
add_subdirectory(tests)
