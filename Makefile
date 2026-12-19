CC = gcc
CFLAGS = -Wall -Wextra -fsanitize=address,undefined
TARGET = bin/main
SRCS = src/main.c src/logging.c src/networking.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
