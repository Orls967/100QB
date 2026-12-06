GO ?= go
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day018a
BIN = build/meguri

.PHONY: all selftest small run workers verify vet race lines clean

all: $(BIN)

$(BIN): go.mod cmd/meguri/main.go $(wildcard internal/*/*.go)
	@mkdir -p build
	$(GO) build -o $(BIN) ./cmd/meguri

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
	@if [ -f $(RUN_DIR)/traces/trace_all_018a.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_all_018a.csv > $(RUN_DIR)/traces/trace_all_018a.csv.gz; fi

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify:
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 018a >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 018a | grep "'018a'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 018a | grep "'018a'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

vet:
	$(GO) vet ./...

race:
	$(GO) test -race ./...

clean:
	rm -rf build $(OUT_DIR)
