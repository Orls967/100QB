CXX ?= c++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude
LDFLAGS = -lpthread -lm

WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day022c

SRCS = $(filter-out src/main.cpp,$(wildcard src/*.cpp))
OBJS = $(patsubst src/%.cpp,build/%.o,$(SRCS))
MAIN_OBJ = build/main.o
BIN = build/catasto
SELFTEST_BIN = build/selftest

.PHONY: all selftest small run workers verify clean

all: $(BIN)

build:
	@mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(OBJS) $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(SELFTEST_BIN): $(OBJS) tests/selftest.cpp | build
	$(CXX) $(CXXFLAGS) $(OBJS) tests/selftest.cpp -o $@ $(LDFLAGS)

selftest: $(SELFTEST_BIN)
	./$(SELFTEST_BIN)

small: $(BIN)
	@mkdir -p $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	@mkdir -p $(RUN_DIR) $(RUN_DIR)/samples $(RUN_DIR)/svgs $(RUN_DIR)/traces $(RUN_DIR)/stages
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)
	./$(BIN) run --workers $(WORKERS) --out $(RUN_DIR) --small-out $(OUT_DIR)
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz
	@if [ -f $(RUN_DIR)/traces/trace_sentinel_022c.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_sentinel_022c.csv > $(RUN_DIR)/traces/trace_sentinel_022c.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify: $(BIN)
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 022c >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 022c | grep "'022c'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 022c | grep "'022c'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

clean:
	rm -rf build $(OUT_DIR)
