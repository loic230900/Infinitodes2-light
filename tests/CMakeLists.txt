set(TEST_SOURCES
    test_main.cpp
    test_vec2.cpp
)

add_executable(tests ${TEST_SOURCES})

target_include_directories(tests PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/external
)

target_link_libraries(tests PRIVATE SDL2::SDL2)

add_test(NAME unit_tests COMMAND tests)
