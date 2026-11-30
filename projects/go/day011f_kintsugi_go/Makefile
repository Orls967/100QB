GO ?= go
WORKERS ?= 8
OUT_DIR ?= ../../../outputs/day011f
BIN = bin/kintsugi

.PHONY: all format vet selftest small run bench workers verify lines clean

all: $(BIN)

$(BIN): go.mod $(shell find cmd internal -name '*.go' 2>/dev/null)
	@mkdir -p bin out $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages $(OUT_DIR)/ecosystems $(OUT_DIR)/audits
	$(GO) build -o $(BIN) ./cmd/kintsugi

format:
	gofmt -w cmd internal

vet:
	$(GO) vet ./...
	@unfmt=$$(gofmt -l cmd internal); if [ -n "$$unfmt" ]; then echo "Unformatted: $$unfmt"; exit 1; fi

selftest: $(BIN)
	./$(BIN) selftest

small: $(BIN)
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	./$(BIN) run --workers $(WORKERS) --out $(OUT_DIR)
	gzip -n -9 -c $(OUT_DIR)/scenarios_all.csv > $(OUT_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(OUT_DIR)/traces/trace_all_011f.csv > $(OUT_DIR)/traces/trace_all_011f.csv.gz

bench: $(BIN)
	./$(BIN) bench --workers $(WORKERS) --out /tmp/day011f_bench

workers: $(BIN)
	./$(BIN) workers 1
	./$(BIN) workers 2
	./$(BIN) workers 4
	./$(BIN) workers 8

verify:
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle >/dev/null
	cd ../../.. && .venv/bin/python -c 'import sys; sys.path.insert(0, "scripts"); import bundle_svgs, merge_scenarios; r1=bundle_svgs.verify("011f"); r2=merge_scenarios.verify_session("011f"); print(r1); print(r2); assert r1["status"]=="OK" and r2["status"]=="OK"'
	./$(BIN) finalize --out $(OUT_DIR)

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("cmd/**/*.go", recursive=True)+glob.glob("internal/**/*.go", recursive=True)); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//")); print(f"Logical Go lines: {n}")'

clean:
	rm -rf bin build
