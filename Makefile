BUILD_DIR := build

.PHONY: all all-tests clean rebuild rebuild-tests run run-tests valgrind valgrind-tests

# Convention : cible courte = action sur le jeu, suffixe -tests = action sur
# la suite doctest uniquement. all/rebuild/run/valgrind operent sur le binaire
# infinitode ; leurs jumeaux -tests sur build/tests/tests.

all:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target infinitode

all-tests:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target tests

clean:
	cmake --build $(BUILD_DIR) --target clean

# rebuild* : nuke les .o de la cible visee, garde la config CMake.
# Pour une rebuild complete (config + tout), faire 'rm -rf build && make all'.
rebuild:
	rm -rf $(BUILD_DIR)/CMakeFiles/infinitode.dir
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target infinitode

rebuild-tests:
	rm -rf $(BUILD_DIR)/tests/CMakeFiles/tests.dir
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --target tests

run: all
	./$(BUILD_DIR)/infinitode

run-tests: all-tests
	cd $(BUILD_DIR) && ctest --output-on-failure

valgrind: all
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --suppressions=valgrind.supp \
	         ./$(BUILD_DIR)/infinitode

valgrind-tests: all-tests
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --errors-for-leak-kinds=definite,indirect \
	         --error-exitcode=1 \
	         ./$(BUILD_DIR)/tests/tests
