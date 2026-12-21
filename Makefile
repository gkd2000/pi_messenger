CC = gcc
AR = ar
CFLAGS = -Wall -Wextra -g

# Path to header files
INC_PATH = -Ilib

# Output directory
BUILD = build

# Targets
APP = $(BUILD)/main
LIB_COMMON = $(BUILD)/libcommon.a
LIB_LOGGING = $(BUILD)/liblogging.a
LIB_GRAPHICS = $(BUILD)/libgraphics.a
LIB_NETWORKING = $(BUILD)/libnetworking.a

# Libraries that we didn't write
LDLIBS = -lncurses -lpanel

all: $(APP)

# Link the final program
$(APP) : $(BUILD)/main.o $(LIB_LOGGING) $(LIB_GRAPHICS) $(LIB_NETWORKING) $(LIB_COMMON)
	$(CC) $(BUILD)/main.o $(LIB_LOGGING) $(LIB_GRAPHICS) $(LIB_NETWORKING) $(LIB_COMMON) $(LDLIBS) -o $@

# Build static libraries
$(BUILD)/lib%.a: $(BUILD)/%.o
	$(AR) rcs $@ $^

# $(LIB_COMMON): $(BUILD)/libcommon.o
# 	$(AR) rcs $@ $^

# $(LIB_LOGGING): $(BUILD)/logging.o
# 	$(AR) rcs $@ $^

# $(LIB_NETWORKING): $(BUILD)/networking.o
# 	$(AR) rcs $@ $^

# $(LIB_GRAPHICS): $(BUILD)/graphics.o
# 	$(AR) rcs $@ $^

# Build object files
$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# $(BUILD)/libcommon.o: src/libcommon.c | $(BUILD)
# 	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# $(BUILD)/logging.o: src/logging.c | $(BUILD)
# 	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# $(BUILD)/networking.o: src/networking.c | $(BUILD)
# 	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# $(BUILD)/graphics.o: src/graphics.c | $(BUILD)
# 	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# $(BUILD)/main.o: src/main.c | $(BUILD)
# 	$(CC) $(CFLAGS) $(INC_PATH) -c $< -o $@

# Make the build directory
$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: all clean
