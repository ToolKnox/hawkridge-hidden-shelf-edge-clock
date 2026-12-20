# Host unit tests for the Hidden Shelf Edge Clock firmware logic (no hardware needed).
# Run from the repository root: make -C firmware/host-tests
CXX ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Werror -I../hidden_shelf_clock
BUILD ?= ./build

all: test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_clock_logic: test_clock_logic.cpp ../hidden_shelf_clock/clock_logic.h | $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

test: $(BUILD)/test_clock_logic
	$(BUILD)/test_clock_logic

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
