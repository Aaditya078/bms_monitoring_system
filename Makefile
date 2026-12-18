CC      ?= gcc
CXX     ?= g++

CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS += -Iinclude

# Google Test is required for the test target. On Debian/Ubuntu install libgtest-dev.
GTEST_CFLAGS ?= $(shell pkg-config --cflags gtest 2>/dev/null)
GTEST_LIBS   ?= $(shell pkg-config --libs gtest_main 2>/dev/null || echo -lgtest -lgtest_main -pthread)

BUILD_DIR := build
APP       := bms_monitor
TEST_APP  := test_bms

C_SOURCES := src/bms.c src/input.c src/storage.c src/report.c
C_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
APP_OBJECT := $(BUILD_DIR)/main.o
TEST_OBJECT := $(BUILD_DIR)/test_bms.o

.PHONY: all run test clean

all: $(APP) $(TEST_APP)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(APP): $(APP_OBJECT) $(C_OBJECTS)
	$(CC) $(CFLAGS) $^ -lm -o $@

$(TEST_OBJECT): tests/test_bms.cpp include/bms.h include/storage.h include/report.h | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(GTEST_CFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST_APP): $(TEST_OBJECT) $(C_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ $(GTEST_LIBS) -lm -o $@

run: $(APP)
	./$(APP)

test: $(TEST_APP)
	./$(TEST_APP)

clean:
	rm -rf $(BUILD_DIR) $(APP) $(TEST_APP)

-include $(APP_OBJECT:.o=.d) $(C_OBJECTS:.o=.d) $(TEST_OBJECT:.o=.d)
