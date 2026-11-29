CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L -O2
SRCS    = main.c parser.c executor.c builtins.c
OBJS    = $(SRCS:.c=.o)
TARGET  = uzshell

.PHONY: all clean test debug

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c shell.h
	$(CC) $(CFLAGS) -c $< -o $@

debug: CFLAGS = -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L -g -O0
debug: clean $(TARGET)

test: $(TARGET)
	./$(TARGET) < test/test_commands.txt

clean:
	rm -f $(OBJS) $(TARGET) /tmp/uzsh_test_*.txt
