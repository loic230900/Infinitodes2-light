BUILD_DIR := build
MAP ?= assets/maps/new_map.txt

.PHONY: run run-tests rebuild rebuild-tests valgrind valgrind-tests editor doxygen clean _build-game _build-tests

# Helpers internes : reconfigurent CMake (idempotent) puis buildent la cible.
_build-game:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target infinitode

_build-tests:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target tests

run: _build-game
	./$(BUILD_DIR)/infinitode

run-tests: _build-game _build-tests
	cd $(BUILD_DIR) && ctest --output-on-failure

# rebuild* : nuke les .o de la cible visee puis chaine sur run / run-tests.
# Pour repartir de zero (config CMake + build) : 'rm -rf build && make run'.
rebuild:
	rm -rf $(BUILD_DIR)/CMakeFiles/infinitode.dir
	$(MAKE) run

rebuild-tests:
	rm -rf $(BUILD_DIR)/tests/CMakeFiles/tests.dir
	$(MAKE) run-tests

valgrind: _build-game
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --suppressions=valgrind.supp \
	         ./$(BUILD_DIR)/infinitode

valgrind-tests: _build-game _build-tests
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --errors-for-leak-kinds=definite,indirect \
	         --error-exitcode=1 \
	         ./$(BUILD_DIR)/tests/tests

editor: _build-game
	./$(BUILD_DIR)/infinitode --editor $(MAP) 10x8

# Genere la doc Doxygen dans docs/ (gitignore). Necessite doxygen installe.
doxygen:
	doxygen Doxyfile

clean:
	cmake --build $(BUILD_DIR) --target clean
