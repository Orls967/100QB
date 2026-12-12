CXX      ?= c++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude
LDFLAGS  := -lpthread -lm

BUILD    := build
BIN      := $(BUILD)/bojagi
BIN_O0   := $(BUILD)/bojagi_o0
TEST_BIN := $(BUILD)/selftest
SRCS     := $(sort $(wildcard src/*.cpp))
LIB_SRCS := $(filter-out src/main.cpp,$(SRCS))
HDRS     := $(sort $(wildcard include/*.hpp))
OBJS     := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SRCS))
LIB_OBJS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(LIB_SRCS))

WORKERS ?= 4
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day024d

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
	@for f in svi_atlas.csv.gz svi_sample.csv.gz ssvi.csv.gz calib.csv.gz convergence.csv.gz; do \
		cmp -s $(OUT_DIR)/w1/$$f $(OUT_DIR)/w2/$$f || exit 1; \
		cmp -s $(OUT_DIR)/w1/$$f $(OUT_DIR)/w4/$$f || exit 1; \
		cmp -s $(OUT_DIR)/w1/$$f $(OUT_DIR)/w8/$$f || exit 1; \
	done
	@echo "WORKERS PARITY OK: 1/2/4/8 bit-identical across all 5 archives"

verify: selftest workers
	$(CXX) -std=c++20 -O0 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude $(SRCS) -o $(BIN_O0) $(LDFLAGS)
	./$(BIN_O0) --mode small --workers 4 --out $(OUT_DIR)/o0
	./$(BIN) --mode small --workers 4 --out $(OUT_DIR)/o2
	@for f in svi_atlas.csv.gz svi_sample.csv.gz ssvi.csv.gz calib.csv.gz convergence.csv.gz; do \
		cmp -s $(OUT_DIR)/o0/$$f $(OUT_DIR)/o2/$$f || exit 1; \
	done
	@echo "O0 vs O2 PARITY OK: bit-identical across all 5 archives"
	./$(BIN) --check-parity

clean:
	rm -rf $(BUILD) $(OUT_DIR)
