CC ?= cc
LOGICAL_LINES := $(shell python3 -c 'import glob; files=sorted(glob.glob("src/*.c")+glob.glob("include/*.h")+glob.glob("tests/*.c")); print(sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//") and not l.strip().startswith("/*") and not l.strip().startswith("*")))')
TOTAL_LINES := $(shell python3 -c 'import glob; files=sorted(glob.glob("src/*.c")+glob.glob("include/*.h")+glob.glob("tests/*.c")); print(sum(1 for f in files for _ in open(f)))')
SPEC_SHA256 := $(shell shasum -a 256 SPEC.md 2>/dev/null | awk '{print $$1}')
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude -DKL_LOGICAL_C_LINES=$(LOGICAL_LINES) -DKL_TOTAL_C_LINES=$(TOTAL_LINES) -DKL_SPEC_SHA256=\"$(SPEC_SHA256)\"
LDFLAGS = -lm -lpthread
WORKERS ?= 8
OUT_DIR ?= ../../../outputs/day015f

SRCS = $(sort $(wildcard src/*.c))
HDRS = $(sort $(wildcard include/*.h))
OBJS = $(patsubst src/%.c,build/%.o,$(SRCS))
OBJS_NOLIBMAIN = $(filter-out build/main.o,$(OBJS))
BIN = build/kleroterion
SELFTEST_BIN = build/selftest

.PHONY: all format selftest small run bench workers verify lines clean

all: $(BIN)

build/%.o: src/%.c $(HDRS) Makefile tests/selftest.c
	@mkdir -p build out $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages
	$(CC) $(CFLAGS) -c $< -o $@

build/selftest.o: tests/selftest.c $(HDRS) Makefile
	@mkdir -p build out
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN): $(OBJS)
	@mkdir -p build out $(OUT_DIR)
	$(CC) $(CFLAGS) $(OBJS) -o $(BIN) $(LDFLAGS)

$(SELFTEST_BIN): $(OBJS_NOLIBMAIN) build/selftest.o
	@mkdir -p build out
	$(CC) $(CFLAGS) $(OBJS_NOLIBMAIN) build/selftest.o -o $(SELFTEST_BIN) $(LDFLAGS)

format:
	@if command -v clang-format >/dev/null 2>&1; then clang-format -i $(SRCS) $(HDRS) tests/selftest.c; else echo "clang-format not found; skipping"; fi

selftest: $(SELFTEST_BIN)
	./$(SELFTEST_BIN)

small: $(BIN)
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	./$(BIN) run --workers $(WORKERS) --out $(OUT_DIR)
	gzip -n -9 -c $(OUT_DIR)/scenarios_all.csv > $(OUT_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(OUT_DIR)/traces/trace_all_015f.csv > $(OUT_DIR)/traces/trace_all_015f.csv.gz

bench: $(BIN)
	./$(BIN) bench --workers $(WORKERS) --out /tmp/day015f_bench

workers: $(BIN)
	./$(BIN) workers 1
	./$(BIN) workers 2
	./$(BIN) workers 4
	./$(BIN) workers 8

verify: $(BIN)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 015f >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 015f | grep "'015f'"
	cd ../../.. && .venv/bin/python -c 'import sys; sys.path.insert(0, "scripts"); import merge_scenarios as m; r=m.verify_session("015f"); print(r); sys.exit(0 if r["status"]=="OK" else 1)'
	./$(BIN) finalize --out $(OUT_DIR)

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("src/*.c")+glob.glob("include/*.h")+glob.glob("tests/*.c")); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//") and not l.strip().startswith("/*") and not l.strip().startswith("*")); print(f"Logical C lines: {n}")'

clean:
	rm -rf build
