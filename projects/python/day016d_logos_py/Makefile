ROOT_VENV_PY := ../../../.venv/bin/python
ROOT_VENV_PT := ../../../.venv/bin/pytest
PYTHON ?= $(if $(wildcard $(ROOT_VENV_PY)),$(ROOT_VENV_PY),$(shell command -v python3))
PYTEST ?= $(if $(wildcard $(ROOT_VENV_PT)),$(ROOT_VENV_PT),pytest)
WORKERS ?= 8
OUT_DIR ?= out
RUN_DIR ?= ../../../outputs/day016d

.PHONY: all selftest small run workers verify bench clean

all:
	$(PYTHON) -m py_compile run.py logos/*.py tests/test_selftest.py

selftest:
	$(PYTEST) -q tests/test_selftest.py

small:
	@mkdir -p $(OUT_DIR)
	$(PYTHON) run.py small --workers $(WORKERS) --out $(OUT_DIR)

run:
	@mkdir -p $(RUN_DIR) $(RUN_DIR)/samples $(RUN_DIR)/svgs $(RUN_DIR)/traces $(RUN_DIR)/stages
	$(PYTHON) run.py small --workers $(WORKERS) --out $(OUT_DIR)
	$(PYTHON) run.py run --workers $(WORKERS) --out $(RUN_DIR) --small-out $(OUT_DIR)
	gzip -n -9 -c $(RUN_DIR)/scenarios_all.csv > $(RUN_DIR)/scenarios_all.csv.gz
	gzip -n -9 -c $(RUN_DIR)/traces/trace_all_016d.csv > $(RUN_DIR)/traces/trace_all_016d.csv.gz

workers:
	@mkdir -p $(RUN_DIR)
	$(PYTHON) run.py workers --workers 1 --out $(RUN_DIR)
	$(PYTHON) run.py workers --workers 2 --out $(RUN_DIR)
	$(PYTHON) run.py workers --workers 4 --out $(RUN_DIR)
	$(PYTHON) run.py workers --workers 8 --out $(RUN_DIR)

verify:
	@mkdir -p $(RUN_DIR)
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py bundle 016d >/dev/null
	cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 016d | grep "'016d'"
	cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 016d | grep "'016d'"
	$(PYTHON) run.py finalize --out $(RUN_DIR) --small-out $(OUT_DIR)

bench:
	@mkdir -p /tmp/day016d_bench
	$(PYTHON) run.py bench --workers $(WORKERS) --out /tmp/day016d_bench

clean:
	rm -rf __pycache__ logos/__pycache__ tests/__pycache__ .pytest_cache $(OUT_DIR)
