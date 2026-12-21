CC = gcc
CFLAGS = -g -O -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer
TARGET = bin/main # Final goal is to compile main
SRCS = src/main.c src/graphics.c src/logging.c src/networking.c # Source files with code
OBJS = $(patsubst src/%.c, obj/%.o, $(SRCS)) # Object files (replace .c extension with .o and put them in obj)
LDLIBS = -lncurses -lpanel

# Running 'make all' rebuilds TARGET
all: $(TARGET)

# TARGET depends on OBJS being present
# Compile TARGET with specified flags and object files, using the libraries in LDLIBS
$(TARGET): $(OBJS) | bin
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)

# Compile all the .o targets. They depend on the respective .c files
obj/%.o: src/%.c | obj
	$(CC) $(CFLAGS) -Ilib -c $< -o $@

# Make the bin or obj directory if either doesn't exist
bin obj:
	mkdir -p $@

clean:
	rm -f $(TARGET) obj/*

.PHONY: all clean
