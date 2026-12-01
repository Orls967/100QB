CARGO ?= cargo
WORKERS ?= 8
OUT_DIR ?= ../../../outputs/day012a
BIN = target/release/koryu

.PHONY: all format lint selftest small run bench workers verify lines clean

all: $(BIN)

$(BIN): Cargo.toml $(shell find src -name '*.rs' 2>/dev/null)
	@mkdir -p out $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages $(OUT_DIR)/ecosystems $(OUT_DIR)/audits
	$(CARGO) build --release

format:
	$(CARGO) fmt

lint:
	$(CARGO) fmt --check
	$(CARGO) clippy --all-targets -- -D warnings

selftest:
	$(CARGO) test --release --test selftest -- --nocapture

small: $(BIN)
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	./$(BIN) run --workers $(WORKERS) --out $(OUT_DIR)
	gzip -n -9 -c $(OUT_DIR)/scenarios_all.csv > $(OUT_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(OUT_DIR)/traces/trace_all_012a.csv > $(OUT_DIR)/traces/trace_all_012a.csv.gz

bench: $(BIN)
	./$(BIN) bench --workers $(WORKERS) --out /tmp/day012a_bench

workers: $(BIN)
	./$(BIN) workers 1
	./$(BIN) workers 2
	./$(BIN) workers 4
	./$(BIN) workers 8

verify:
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle >/dev/null
	cd ../../.. && .venv/bin/python -c 'import sys; sys.path.insert(0, "scripts"); import bundle_svgs, merge_scenarios; r1=bundle_svgs.verify("012a"); r2=merge_scenarios.verify_session("012a"); print(r1); print(r2); assert r1["status"]=="OK" and r2["status"]=="OK"'
	./$(BIN) finalize --out $(OUT_DIR)

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("src/**/*.rs", recursive=True)+glob.glob("tests/**/*.rs", recursive=True)); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//")); print(f"Logical Rust lines: {n}")'

clean:
	rm -rf target out
