BUILD_DIR := build

.PHONY: all all-game all-tests clean rebuild-game rebuild-tests test run valgrind-tests valgrind-game

all:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR)

all-game:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target infinitode

all-tests:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target tests

clean:
	cmake --build $(BUILD_DIR) --target clean

# rebuild-X : nuke uniquement les .o de la cible X, garde la config CMake.
# Pour une rebuild complete (config + tout), faire 'rm -rf build && make'.
rebuild-game:
	rm -rf $(BUILD_DIR)/CMakeFiles/infinitode.dir
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target infinitode

rebuild-tests:
	rm -rf $(BUILD_DIR)/tests/CMakeFiles/tests.dir
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target tests

test: all-tests
	cd $(BUILD_DIR) && ctest --output-on-failure

run: all-game
	./$(BUILD_DIR)/infinitode

valgrind-tests: all-tests
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --errors-for-leak-kinds=definite,indirect \
	         --error-exitcode=1 \
	         ./$(BUILD_DIR)/tests/tests

valgrind-game: all-game
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --suppressions=valgrind.supp \
	         ./$(BUILD_DIR)/infinitode
