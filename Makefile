CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
BUILD   := build
BIN     := $(BUILD)/graphic

SRCS := src/lexer.c src/main.c
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

.PHONY: all test clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD)/%.o: src/%.c src/token.h src/lexer.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/unit_lexer: tests/unit_lexer.c $(BUILD)/lexer.o src/lexer.h src/token.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/unit_lexer.c $(BUILD)/lexer.o

test: $(BIN) $(BUILD)/unit_lexer
	./$(BUILD)/unit_lexer
	./tests/run_tests.sh $(BIN)

clean:
	rm -rf $(BUILD)
