GO ?= go
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day016e
BIN = build/hydria

.PHONY: all selftest small run workers verify bench clean

all: $(BIN)

$(BIN): go.mod cmd/hydria/main.go $(wildcard internal/*/*.go)
	@mkdir -p build
	$(GO) build -o $(BIN) ./cmd/hydria

selftest:
	$(GO) test -v ./...

small: $(BIN)
	@mkdir -p $(OUT_DIR)
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)

run: $(BIN)
	@mkdir -p $(RUN_DIR) $(RUN_DIR)/samples $(RUN_DIR)/svgs $(RUN_DIR)/traces $(RUN_DIR)/stages
	./$(BIN) small --workers $(WORKERS) --out $(OUT_DIR)
	./$(BIN) run --workers $(WORKERS) --out $(RUN_DIR) --small-out $(OUT_DIR)
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(RUN_DIR)/traces/trace_all_016e.csv > $(RUN_DIR)/traces/trace_all_016e.csv.gz

workers: $(BIN)
	@mkdir -p $(RUN_DIR)
	./$(BIN) workers --workers 1 --out $(RUN_DIR)
	./$(BIN) workers --workers 2 --out $(RUN_DIR)
	./$(BIN) workers --workers 4 --out $(RUN_DIR)
	./$(BIN) workers --workers 8 --out $(RUN_DIR)

verify: $(BIN)
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 016e >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 016e | grep "'016e'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 016e | grep "'016e'"
	./$(BIN) finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

bench: $(BIN)
	@mkdir -p /tmp/day016e_bench
	./$(BIN) bench --workers $(WORKERS) --out /tmp/day016e_bench

clean:
	rm -rf build $(OUT_DIR)
