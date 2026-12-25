CC ?= clang
STD := -std=c11
WARN := -Wall -Wextra -Werror -pedantic
INC := -Iinclude
CFLAGS := $(STD) $(WARN) $(INC)
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR := build
TARGET := $(BUILD_DIR)/zevqir
TEST_SMOKE := $(BUILD_DIR)/test_smoke

SRC := src/main.c

.PHONY: all debug test valgrind clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SRC) include/version.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

debug: $(SRC) include/version.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(SRC) -o $(TARGET)

$(TEST_SMOKE): tests/test_smoke.c include/version.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_smoke.c -o $(TEST_SMOKE)

test: $(TEST_SMOKE)
	./$(TEST_SMOKE)

valgrind: all
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
