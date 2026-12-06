CARGO ?= cargo
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day018g
BIN = target/release/waterschap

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
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz
	@if [ -f $(RUN_DIR)/traces/trace_sentinel_018g.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_sentinel_018g.csv > $(RUN_DIR)/traces/trace_sentinel_018g.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify: $(BIN)
	@mkdir -p $(RUN_DIR)
	@for n in $$(seq -w 1 40); do \
		mkdir -p ../../../outputs/day018g$$n; \
		(cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 018g$$n >/dev/null && .venv/bin/python scripts/bundle_svgs.py verify 018g$$n | grep "'018g$$n'") || exit 1; \
	done
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 018g | grep "'018g'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

lint:
	$(CARGO) clippy --all-targets -- -D warnings

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("src/**/*.rs", recursive=True)+glob.glob("tests/**/*.rs", recursive=True)); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//")); print(f"Logical Rust lines: {n}")'

clean:
	rm -rf target $(OUT_DIR)
