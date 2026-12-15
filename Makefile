CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -Iinclude -pthread
LDFLAGS := -pthread -lm

HAS_GTK_PC := $(shell pkg-config --exists gtk+-3.0 2>/dev/null && echo 1 || echo 0)

ifeq ($(HAS_GTK_PC),1)
    GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
    GTK_LIBS   := $(shell pkg-config --libs gtk+-3.0)
else
    GTK_CFLAGS :=
    GTK_LIBS   := /usr/lib/x86_64-linux-gnu/libgtk-3.so.0 \
                  /usr/lib/x86_64-linux-gnu/libgdk-3.so.0 \
                  /usr/lib/x86_64-linux-gnu/libcairo.so.2 \
                  /usr/lib/x86_64-linux-gnu/libgobject-2.0.so.0 \
                  /usr/lib/x86_64-linux-gnu/libglib-2.0.so.0
endif

BUILD_DIR := build
TARGET    := sleeping_barber
TEST_BIN  := $(BUILD_DIR)/test_simulation

CORE_SRCS := src/barber_shop.c
GUI_SRCS  := src/gui.c src/main.c
CORE_OBJS := $(BUILD_DIR)/barber_shop.o
GUI_OBJS  := $(BUILD_DIR)/gui.o $(BUILD_DIR)/main.o

.PHONY: all run run-cli test valgrind setup clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/barber_shop.o: src/barber_shop.c include/barber_shop.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui.o: src/gui.c include/gui.h include/gtk_compat.h include/barber_shop.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(BUILD_DIR)/main.o: src/main.c include/gui.h include/barber_shop.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(TARGET): $(CORE_OBJS) $(GUI_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(GTK_LIBS) $(LDFLAGS)

$(TEST_BIN): tests/test_simulation.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

run-cli: $(TARGET)
	./$(TARGET) --cli

test: $(TEST_BIN) $(TARGET)
	./$(TEST_BIN)
	@echo "--- GTK3 GUI Duman Testi (Xvfb) ---"
	xvfb-run -a ./$(TARGET) --haircut-ms 150 --auto-close-ms 700 --auto-screenshot $(BUILD_DIR)/smoke_gui.png
	test -s $(BUILD_DIR)/smoke_gui.png
	@echo "GUI Duman Testi BAŞARILI: $(BUILD_DIR)/smoke_gui.png"

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TARGET) --cli --haircut-ms 100 --arrival-ms 25

setup:
	sudo apt-get update && sudo apt-get install -y build-essential libgtk-3-dev pkg-config valgrind xvfb

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
