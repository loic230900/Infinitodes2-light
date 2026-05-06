set(TEST_SOURCES
    test_main.cpp
    test_vec2.cpp
    test_map.cpp
    test_enemy.cpp
    test_wave.cpp
    test_tower.cpp
    test_modifier.cpp
    test_projectile.cpp
    test_font.cpp
    test_input_handler.cpp
    test_texture.cpp
    test_texture_manager.cpp
    test_hud.cpp
    test_partie.cpp
    test_entity_list.cpp
    ../src/Map.cpp
    ../src/Enemy.cpp
    ../src/Wave.cpp
    ../src/Tower.cpp
    ../src/Modifier.cpp
    ../src/Projectile.cpp
    ../src/Renderer.cpp
    ../src/Window.cpp
    ../src/Font.cpp
    ../src/InputHandler.cpp
    ../src/Texture.cpp
    ../src/TextureManager.cpp
    ../src/HUD.cpp
    ../src/Partie.cpp
    ../src/PlayingScene.cpp
    ../src/EndScene.cpp
    ../src/Game.cpp
)

add_executable(tests ${TEST_SOURCES})

target_include_directories(tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/external
)

target_link_libraries(tests PRIVATE
    SDL2::SDL2
    SDL2_ttf::SDL2_ttf
    SDL2_image::SDL2_image         
)
