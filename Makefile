# before/after of the cycle() switch, built with `cc -Os`,
# across widths 4/8/9/16/32/48/64/65 and the nearly/reverse/random/2n patterns.
#
#   make           run it
#   make legacy    the original hand-run bench.c loop

PYTHON ?= python3

.PHONY: run legacy
run:
	$(PYTHON) runbench.py

legacy:
	cc -O2 -o bench bench.c && ./bench

clean:
	rm -f *.o
