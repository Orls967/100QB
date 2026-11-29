CXX      := c++
CXXFLAGS := -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror -pedantic
LDFLAGS  := -lpthread

BUILD    := build
BIN      := $(BUILD)/nawasagara
TEST_BIN := $(BUILD)/test_nawasagara
SRCS     := $(sort $(wildcard src/*.cpp))
LIB_SRCS := $(filter-out src/main.cpp,$(SRCS))
HDRS     := $(sort $(wildcard src/*.hpp))
OBJS     := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SRCS))
LIB_OBJS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(LIB_SRCS))

WORKERS ?= 4
SCALE   ?= full

.PHONY: all test run lines clean

all: $(BIN)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(OBJS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(TEST_BIN): tests/test_nawasagara.cpp $(LIB_OBJS) $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc tests/test_nawasagara.cpp $(LIB_OBJS) -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

run: $(BIN)
	WORKERS=$(WORKERS) SCALE=$(SCALE) ./$(BIN) run

lines: $(BIN)
	./$(BIN) lines

clean:
	rm -rf $(BUILD)
