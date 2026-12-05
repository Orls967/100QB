GO ?= go
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day017c
BIN = build/tatara

.PHONY: all selftest small run workers verify vet race lines clean

all: $(BIN)

$(BIN): go.mod cmd/tatara/main.go $(wildcard internal/*/*.go)
	@mkdir -p build
	$(GO) build -o $(BIN) ./cmd/tatara

selftest:
	$(GO) test ./...

small: $(BIN)
	@mkdir -p $(OUT_DIR) $(OUT_DIR)/samples $(OUT_DIR)/svgs $(OUT_DIR)/traces $(OUT_DIR)/stages
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	@mkdir -p $(RUN_DIR) $(RUN_DIR)/samples $(RUN_DIR)/svgs $(RUN_DIR)/traces $(RUN_DIR)/stages
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)
	./$(BIN) run --workers $(WORKERS) --out $(RUN_DIR) --small-out $(OUT_DIR)
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz
	@if [ -f $(RUN_DIR)/traces/trace_all_017c.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_all_017c.csv > $(RUN_DIR)/traces/trace_all_017c.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify: $(BIN)
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 017c >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 017c | grep "'017c'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 017c | grep "'017c'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

vet:
	$(GO) vet ./...

race:
	$(GO) test -race ./...

lines:
	@python3 -c 'import glob; files=sorted(glob.glob("cmd/**/*.go", recursive=True)+glob.glob("internal/**/*.go", recursive=True)+glob.glob("*_test.go")); n=sum(1 for f in files for l in open(f) if l.strip() and not l.strip().startswith("//")); print(f"Logical Go lines: {n}")'

clean:
	rm -rf build $(OUT_DIR)
