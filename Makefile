CC = clang
CFLAGS = -std=c11 -Wall -Wextra -O2
TARGET = build/zevqir
SRC = main.c compiler/lexer.c compiler/parser.c runtime/http.c

all:
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

debug:
	@mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -g -O0 -fsanitize=address,undefined $(SRC) -o $(TARGET)

clean:
	rm -rf build
