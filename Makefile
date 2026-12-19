CC ?= gcc
CXX ?= g++
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -Iinclude
LDLIBS ?= -lm
BUILD_DIR := build

APP_C_SOURCES := src/main.c src/ui.c src/record.c src/validation.c \
                 src/file_handler.c src/report.c
CORE_C_SOURCES := src/record.c src/validation.c src/file_handler.c src/report.c
TEST_CPP_SOURCES := tests/test_record.cpp tests/test_validation.cpp tests/test_report.cpp
APP_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_C_SOURCES))
CORE_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(CORE_C_SOURCES))
TEST_OBJECTS := $(patsubst tests/%.cpp,$(BUILD_DIR)/%.o,$(TEST_CPP_SOURCES))

GTEST_PKG_LIBS := $(shell pkg-config --libs gtest 2>/dev/null)
ifeq ($(strip $(GTEST_PKG_LIBS)),)
GTEST_LIBS ?= -lgtest -lgtest_main -pthread
else
GTEST_LIBS ?= $(GTEST_PKG_LIBS) -lgtest_main -pthread
endif
GTEST_CFLAGS ?= $(shell pkg-config --cflags gtest 2>/dev/null)

.PHONY: all run test clean

all: $(BUILD_DIR)/water_quality_monitor

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: tests/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(GTEST_CFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/water_quality_monitor: $(APP_OBJECTS)
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/water_quality_tests: $(CORE_OBJECTS) $(TEST_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ $(GTEST_LIBS) $(LDLIBS) -o $@

run: all
	./$(BUILD_DIR)/water_quality_monitor

test: $(BUILD_DIR)/water_quality_tests
	./$(BUILD_DIR)/water_quality_tests

clean:
	rm -rf $(BUILD_DIR) summary_report.txt

-include $(APP_OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d)
