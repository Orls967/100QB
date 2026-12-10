WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day021p

.PHONY: all selftest small run workers verify

all:
	npm run build

selftest:
	npm test

small:
	@mkdir -p $(OUT_DIR)
	npm run small -- --workers $(WORKERS) --out $(OUT_DIR)

run:
	@mkdir -p $(RUN_DIR) $(RUN_DIR)/samples $(RUN_DIR)/svgs $(RUN_DIR)/traces $(RUN_DIR)/stages
	npm run small -- --workers $(WORKERS) --out $(OUT_DIR)
	npm run run -- --workers $(WORKERS) --out $(RUN_DIR) --small-out $(OUT_DIR)
	@if [ -f $(RUN_DIR)/scenarios_all.csv ]; then gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz; fi
	@if [ -f $(RUN_DIR)/traces/trace_sentinel_021p.csv ]; then gzip -n -9 -c $(RUN_DIR)/traces/trace_sentinel_021p.csv > $(RUN_DIR)/traces/trace_sentinel_021p.csv.gz; fi

workers:
	@mkdir -p $(RUN_DIR)
	npm run workers -- --workers 1 --out $(RUN_DIR)
	npm run workers -- --workers 2 --out $(RUN_DIR)
	npm run workers -- --workers 4 --out $(RUN_DIR)
	npm run workers -- --workers 8 --out $(RUN_DIR)

verify:
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 021p >/dev/null
	npm run verify -- --out $(RUN_DIR) --small-out $(OUT_DIR)
