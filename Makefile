CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11
CPPFLAGS = -Iinclude

TARGET = cinder
PIPELINE_TEST = tests/test_pipeline

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

src/%.o: src/%.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(PIPELINE_TEST): tests/test_pipeline.c src/pipeline.c src/parser.c src/builtins.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@

test: $(TARGET) $(PIPELINE_TEST)
	./$(PIPELINE_TEST)
	bash tests/test_shell.sh ./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET) $(PIPELINE_TEST)


