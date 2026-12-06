GO ?= go
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day017d
BIN = build/antikythera

.PHONY: all selftest small run workers verify vet race lines clean

all: $(BIN)

$(BIN): go.mod cmd/antikythera/main.go $(wildcard internal/*/*.go)
	@mkdir -p build
	$(GO) build -o $(BIN) ./cmd/antikythera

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
	@if [ -f $(RUN_DIR)/traces/trace_all_017d.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_all_017d.csv > $(RUN_DIR)/traces/trace_all_017d.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify:
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 017d >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 017d | grep "'017d'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 017d | grep "'017d'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

vet:
	$(GO) vet ./...

race:
	$(GO) test -race ./...

clean:
	rm -rf build $(OUT_DIR)
