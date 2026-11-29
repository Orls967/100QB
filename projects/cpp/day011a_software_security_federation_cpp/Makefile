CXX      := c++
CXXFLAGS := -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Werror
LDFLAGS  := -lpthread

BUILD    := build
BIN      := $(BUILD)/federation
TEST_BIN := $(BUILD)/test_federation
SRCS     := $(sort $(wildcard src/*.cpp))
LIB_SRCS := $(filter-out src/main.cpp,$(SRCS))
HDRS     := $(sort $(wildcard src/*.hpp))
OBJS     := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SRCS))
LIB_OBJS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(LIB_SRCS))

WORKERS ?= 4
SCALE   ?= full
OUT_DIR ?= out

.PHONY: all test selftest run small bench lines clean

all: $(BIN)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(OBJS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(TEST_BIN): tests/test_federation.cpp $(LIB_OBJS) $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc tests/test_federation.cpp $(LIB_OBJS) -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

selftest: $(BIN)
	./$(BIN) selftest

small: $(BIN)
	SCALE=small WORKERS=$(WORKERS) ./$(BIN) run --out $(OUT_DIR)

run: $(BIN)
	WORKERS=$(WORKERS) SCALE=$(SCALE) ./$(BIN) run --out $(OUT_DIR)

bench: $(BIN)
	WORKERS=$(WORKERS) SCALE=$(SCALE) ./$(BIN) bench --out $(OUT_DIR)

lines: $(BIN)
	./$(BIN) lines

clean:
	rm -rf $(BUILD)
