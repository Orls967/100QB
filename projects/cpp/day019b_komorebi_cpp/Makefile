CXX ?= c++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude
LDFLAGS = -lpthread -lm

WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day019b

SRCS = $(filter-out src/main.cpp,$(wildcard src/*.cpp))
OBJS = $(patsubst src/%.cpp,build/%.o,$(SRCS))
MAIN_OBJ = build/main.o
BIN = build/komorebi
SELFTEST_BIN = build/selftest

.PHONY: all selftest small run workers verify lines clean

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
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz && rm -f $(RUN_DIR)/scenarios_all.csv
	@if [ -f $(RUN_DIR)/manifest.txt ]; then gzip -n -9 -c $(RUN_DIR)/manifest.txt > $(RUN_DIR)/manifest.txt.gz && rm -f $(RUN_DIR)/manifest.txt; fi
	@if [ -f $(RUN_DIR)/traces/trace_sentinel.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_sentinel.csv > $(RUN_DIR)/traces/trace_sentinel.csv.gz && rm -f $(RUN_DIR)/traces/trace_sentinel.csv; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify: $(BIN)
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 019b >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 019b | grep "'019b'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 019b | grep "'019b'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("include/*.hpp")+glob.glob("src/*.cpp")+glob.glob("tests/*.cpp")); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//") and not l.strip().startswith("/*") and not l.strip().startswith("*")); print(f"Logical C++ lines: {n}")'

clean:
	rm -rf build *.o $(OUT_DIR)
