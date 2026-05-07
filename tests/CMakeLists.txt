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

    ../src/loop/Game.cpp
    ../src/loop/PlayingScene.cpp
    ../src/loop/EndScene.cpp
    ../src/loop/EditorScene.cpp
    ../src/loop/Editor.cpp

    ../src/world/Partie.cpp
    ../src/world/Tower.cpp
    ../src/world/Enemy.cpp
    ../src/world/Projectile.cpp
    ../src/world/Wave.cpp
    ../src/world/Modifier.cpp
    ../src/world/Map.cpp

    ../src/render/Window.cpp
    ../src/render/Renderer.cpp
    ../src/render/Texture.cpp
    ../src/render/TextureManager.cpp
    ../src/render/SpriteRegistry.cpp
    ../src/render/Font.cpp
    ../src/render/HUD.cpp
    ../src/render/HudButton.cpp
    ../src/render/HudTopBar.cpp
    ../src/render/HudSidePanel.cpp
    ../src/render/HudBottomBar.cpp
    ../src/render/HudEndOverlay.cpp

    ../src/input/InputHandler.cpp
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

add_test(
    NAME tests
    COMMAND tests
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
