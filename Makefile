CC := clang
STD := -std=c11
WARN := -Wall -Wextra -Werror -pedantic
INC := -Iinclude
CFLAGS := $(STD) $(WARN) $(INC)
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR := build
TARGET := $(BUILD_DIR)/zevqir
TEST_SMOKE := $(BUILD_DIR)/test_smoke
TEST_CLI := $(BUILD_DIR)/test_cli

LIB_SRC := src/cli.c
SRC := src/main.c $(LIB_SRC)
HEADERS := include/version.h include/cli.h

.PHONY: all debug test valgrind clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SRC) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

debug: $(SRC) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(SRC) -o $(TARGET)

$(TEST_SMOKE): tests/test_smoke.c include/version.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_smoke.c -o $(TEST_SMOKE)

$(TEST_CLI): tests/test_cli.c $(LIB_SRC) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_cli.c $(LIB_SRC) -o $(TEST_CLI)

test: $(TEST_SMOKE) $(TEST_CLI)
	./$(TEST_SMOKE)
	./$(TEST_CLI)

valgrind: all $(TEST_CLI)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) --version
	valgrind --leak-check=full --error-exitcode=1 ./$(TEST_CLI)

clean:
	rm -rf $(BUILD_DIR)
