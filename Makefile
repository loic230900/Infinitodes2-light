BUILD_DIR := build

.PHONY: all clean rebuild test run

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
