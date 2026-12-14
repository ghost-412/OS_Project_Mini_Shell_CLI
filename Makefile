CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -O2
SRCS = src/main.c src/parser.c src/builtins.c src/executor.c
TARGET = mini_shell

all: $(TARGET)

$(TARGET): $(SRCS) src/shell.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET) *.txt
