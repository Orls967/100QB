CC ?= cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -ffp-contract=off -Isrc
LDFLAGS = -lm -lpthread
WORKERS ?= 8
OUT_DIR ?= ../../../outputs/day011e

SRCS = $(sort $(wildcard src/*.c))
HDRS = $(sort $(wildcard src/*.h))
OBJS = $(patsubst src/%.c,build/%.o,$(SRCS))
BIN = build/nemawashi

.PHONY: all format selftest small run bench workers lines clean

all: $(BIN)

build/%.o: src/%.c $(HDRS) Makefile
	@mkdir -p build out $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages $(OUT_DIR)/ecosystems $(OUT_DIR)/audits
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN): $(OBJS)
	@mkdir -p build out $(OUT_DIR)
	$(CC) $(CFLAGS) $(OBJS) -o $(BIN) $(LDFLAGS)

format:
	@if command -v clang-format >/dev/null 2>&1; then clang-format -i $(SRCS) $(HDRS); else echo "clang-format not found; skipping"; fi

selftest: $(BIN)
	./$(BIN) selftest

small: $(BIN)
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	./$(BIN) run --workers $(WORKERS) --out $(OUT_DIR)
	gzip -n -9 -c $(OUT_DIR)/scenarios_all.csv > $(OUT_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(OUT_DIR)/traces/trace_all_011e.csv > $(OUT_DIR)/traces/trace_all_011e.csv.gz

bench: $(BIN)
	./$(BIN) bench --workers $(WORKERS) --out /tmp/day011e_bench

workers: $(BIN)
	./$(BIN) workers 1
	./$(BIN) workers 2
	./$(BIN) workers 4
	./$(BIN) workers 8

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("src/*.c")+glob.glob("src/*.h")); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//") and not l.strip().startswith("/*") and not l.strip().startswith("*")); print(f"Effective C lines: {n}")'

clean:
	rm -rf build
