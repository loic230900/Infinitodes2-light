BUILD_DIR := build

.PHONY: all clean rebuild test run valgrind-tests valgrind-game

all:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR)

clean:
	cmake --build $(BUILD_DIR) --target clean

rebuild:
	rm -rf $(BUILD_DIR)
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR)

test: all
	cd $(BUILD_DIR) && ctest --output-on-failure

run: all
	./$(BUILD_DIR)/infinitode

valgrind-tests: all
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --errors-for-leak-kinds=definite,indirect \
	         --error-exitcode=1 \
	         ./$(BUILD_DIR)/tests/tests

valgrind-game: all
	valgrind --leak-check=full \
	         --show-leak-kinds=definite,indirect \
	         --suppressions=valgrind.supp \
	         ./$(BUILD_DIR)/infinitode
