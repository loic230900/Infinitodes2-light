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
    src/Window.cpp
    src/Renderer.cpp
    src/Map.cpp
    src/Enemy.cpp
    src/Tower.cpp
    src/Modifier.cpp
    src/Projectile.cpp
    src/Wave.cpp
    src/Partie.cpp
    src/PlayingScene.cpp
    src/EndScene.cpp
    src/Game.cpp
    src/InputHandler.cpp
    src/Font.cpp
    src/HUD.cpp
    src/Texture.cpp
    src/TextureManager.cpp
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
