CXX ?= c++
LOGICAL_LINES := $(shell python3 -c 'import glob; files=sorted(glob.glob("src/*.cpp")+glob.glob("include/*.hpp")+glob.glob("tests/*.cpp")); print(sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//") and not l.strip().startswith("/*") and not l.strip().startswith("*")))')
TOTAL_LINES := $(shell python3 -c 'import glob; files=sorted(glob.glob("src/*.cpp")+glob.glob("include/*.hpp")+glob.glob("tests/*.cpp")); print(sum(1 for f in files for _ in open(f)))')
SPEC_SHA256 := $(shell shasum -a 256 SPEC.md 2>/dev/null | awk '{print $$1}')

CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude
DEFS = -DTRANSHUMANCE_LOGICAL_LINES=$(LOGICAL_LINES) -DTRANSHUMANCE_TOTAL_LINES=$(TOTAL_LINES) -DTRANSHUMANCE_SPEC_SHA256=\"$(SPEC_SHA256)\"
LDFLAGS = -lpthread -lm

WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day018d

SRCS = $(sort $(wildcard src/*.cpp))
HDRS = $(sort $(wildcard include/*.hpp))
OBJS = $(patsubst src/%.cpp,build/%.o,$(SRCS))
OBJS_NOLIBMAIN = $(filter-out build/main.o,$(OBJS))
BIN = build/transhumance
SELFTEST_BIN = build/selftest

.PHONY: all selftest small run workers verify clean

all: $(BIN)

build/%.o: src/%.cpp $(HDRS) Makefile
	@mkdir -p build $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(DEFS) -c $< -o $@

build/selftest.o: tests/selftest.cpp $(HDRS) Makefile
	@mkdir -p build $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(DEFS) -c $< -o $@

$(BIN): $(OBJS)
	@mkdir -p build $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(BIN) $(LDFLAGS)

$(SELFTEST_BIN): $(OBJS_NOLIBMAIN) build/selftest.o
	@mkdir -p build $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(OBJS_NOLIBMAIN) build/selftest.o -o $(SELFTEST_BIN) $(LDFLAGS)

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
	@if [ -f $(RUN_DIR)/traces/trace_all_018d.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_all_018d.csv > $(RUN_DIR)/traces/trace_all_018d.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify:
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 018d >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 018d | grep "'018d'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 018d | grep "'018d'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

clean:
	rm -rf build $(OUT_DIR)
