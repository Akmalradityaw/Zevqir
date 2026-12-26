CC := clang
STD := -std=c11
WARN := -Wall -Wextra -Werror -pedantic
INC := -Iinclude
CFLAGS := $(STD) $(WARN) $(INC)
LDFLAGS := -lm
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer
WIN_CC := x86_64-w64-mingw32-gcc
WIN_TARGET := $(BUILD_DIR)/zevqir.exe
WIN_LDFLAGS := -static -lws2_32 -lm

BUILD_DIR := build
TARGET := $(BUILD_DIR)/zevqir
TEST_SMOKE := $(BUILD_DIR)/test_smoke
TEST_CLI := $(BUILD_DIR)/test_cli

LIB_SRC := \
	src/cli.c \
	src/diag.c \
	src/file_loader.c \
	src/lexer.c \
	src/token_util.c \
	src/ast.c \
	src/parser.c \
	src/parser_stmt.c \
	src/parser_decl.c \
	src/types.c \
	src/value.c \
	src/array.c \
	src/map.c \
	src/struct_val.c \
	src/env.c \
	src/cast.c \
	src/arena.c \
	src/dotenv.c \
	src/json_parse.c \
	src/json_write.c \
	src/eval_ops.c \
	src/eval_ctrl.c \
	src/eval_fn.c \
	src/eval.c \
	src/builtins_io.c \
	src/builtins_stdin.c \
	src/builtins_std.c \
	src/builtins_fs.c \
	src/builtins_http.c \
	src/http_parse.c \
	src/http_router.c \
	src/http_server.c \
	src/repl.c \
	src/fmt.c \
	src/lsp.c \
	src/vm.c

SRC := src/main.c $(LIB_SRC)
HEADERS := $(wildcard include/*.h)

.PHONY: all debug windows test e2e valgrind clean

all: $(TARGET)

windows: $(WIN_TARGET)

$(WIN_TARGET): $(SRC) $(HEADERS) | $(BUILD_DIR)
	$(WIN_CC) $(CFLAGS) $(SRC) $(WIN_LDFLAGS) -o $(WIN_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SRC) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

debug: $(SRC) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

$(TEST_SMOKE): tests/test_smoke.c include/version.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_smoke.c -o $(TEST_SMOKE)

$(TEST_CLI): tests/test_cli.c src/cli.c include/version.h include/cli.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) tests/test_cli.c src/cli.c -o $(TEST_CLI)

test: $(TEST_SMOKE) $(TEST_CLI)
	./$(TEST_SMOKE)
	./$(TEST_CLI)

e2e: all
	bash tests/test_e2e.sh

valgrind: all $(TEST_CLI)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) --version
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) run examples/hello.zvk
	valgrind --leak-check=full --error-exitcode=1 ./$(TEST_CLI)

clean:
	rm -rf $(BUILD_DIR)
