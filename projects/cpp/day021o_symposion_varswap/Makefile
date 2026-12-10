CXX      ?= c++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude
LDFLAGS  := -lpthread -lm

BUILD    := build
BIN      := $(BUILD)/symposion
TEST_BIN := $(BUILD)/selftest
SRCS     := $(sort $(wildcard src/*.cpp))
LIB_SRCS := $(filter-out src/main.cpp,$(SRCS))
HDRS     := $(sort $(wildcard include/*.hpp))
OBJS     := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SRCS))
LIB_OBJS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(LIB_SRCS))

WORKERS ?= 4
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day021o

.PHONY: all selftest small run workers verify clean

all: $(BIN)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(OBJS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(TEST_BIN): tests/selftest.cpp $(LIB_OBJS) $(HDRS) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/selftest.cpp $(LIB_OBJS) -o $@ $(LDFLAGS)

selftest: $(TEST_BIN)
	./$(TEST_BIN)

small: $(BIN)
	./$(BIN) --mode small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	./$(BIN) --mode full --workers $(WORKERS) --out $(RUN_DIR)

workers: $(BIN)
	@for w in 1 2 4 8; do \
		./$(BIN) --mode small --workers $$w --out $(OUT_DIR)/w$$w; \
	done
	@cmp -s $(OUT_DIR)/w1/grid.csv.gz $(OUT_DIR)/w2/grid.csv.gz
	@cmp -s $(OUT_DIR)/w1/grid.csv.gz $(OUT_DIR)/w4/grid.csv.gz
	@cmp -s $(OUT_DIR)/w1/grid.csv.gz $(OUT_DIR)/w8/grid.csv.gz
	@echo "WORKERS PARITY OK: 1/2/4/8 bit-identical"

verify: selftest workers
	@echo "Checking -O0 vs -O2 parity on small mode..."
	$(CXX) -std=c++20 -O0 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude $(SRCS) -o $(BUILD)/symposion_o0 $(LDFLAGS)
	./$(BUILD)/symposion_o0 --mode small --workers 4 --out $(OUT_DIR)/o0
	./$(BIN) --mode small --workers 4 --out $(OUT_DIR)/o2
	cmp -s $(OUT_DIR)/o0/grid.csv.gz $(OUT_DIR)/o2/grid.csv.gz
	./$(BIN) --check-parity

clean:
	rm -rf $(BUILD)
