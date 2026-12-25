TARGET = image2ascii

CC = gcc
WEBP_CFLAGS := $(shell pkg-config --cflags libwebp 2>/dev/null)
WEBP_LIBS := $(shell pkg-config --libs libwebp 2>/dev/null || echo -lwebp)
CFLAGS = -Wall -Wextra -std=c11 -g -O2 -Iinclude $(WEBP_CFLAGS)

SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all clean test

all: $(BUILD_DIR) $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ -lm $(WEBP_LIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

test: all
	sh test/test_webp.sh
	sh test/test_render.sh
	gcc $(CFLAGS) test/test_render.c build/file_utils.o build/render.o build/stb_impl.o -o test/test_render -lm $(WEBP_LIBS)
	test/test_render
	rm -f test/test_render

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(TARGET)