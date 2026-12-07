CARGO ?= cargo
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day019d
BIN = target/release/kairos

.PHONY: all selftest small run workers verify lint lines clean

all: $(BIN)

$(BIN): Cargo.toml $(shell find src -name '*.rs' 2>/dev/null)
	$(CARGO) build --release

selftest:
	$(CARGO) test --release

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
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 019d >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 019d | grep "'019d'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 019d | grep "'019d'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

lint:
	$(CARGO) clippy --all-targets -- -D warnings

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("src/**/*.rs", recursive=True)+glob.glob("tests/**/*.rs", recursive=True)); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//")); print(f"Logical Rust lines: {n}")'

clean:
	rm -rf target $(OUT_DIR)
