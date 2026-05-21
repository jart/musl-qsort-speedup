#!/usr/bin/env python3
"""runbench.py — before/after of the cycle() switch, built with `cc -Os`.

Compiles sortbench.c twice with `cc -Os` (switch off = "before", switch on =
"after"), runs both, and prints one table per data pattern showing the sort
time per element for each element width.

Widths 9 and 65 are deliberately *not* handled by the switch, so their
before/after numbers should match — they show the unchanged generic path.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "sortbench.c")
CC = os.environ.get("CC", "cc")
WIDTHS = [4, 8, 9, 12, 16, 24, 32, 40]
PATTERNS = ["nearly", "reverse", "random"] # "2n", "sawtooth", "valley", "alternate", "bitrev", "lowcar"d
# widths the cycle() switch has a dedicated case for (see smoothsort.h)
SWITCH_SIZES = {4, 8, 12, 16, 20, 24, 28, 32}


def build_and_run(defines):
    out = "/tmp/sortbench_" + "_".join(d.split("=")[-1] for d in defines)
    cmd = [CC, "-Os"] + defines + [f"-I{HERE}", SRC, "-o", out]
    subprocess.run(cmd, check=True)
    res = subprocess.run([out] + [str(w) for w in WIDTHS],
                         capture_output=True, text=True, check=True)
    data = {}  # (width, pattern) -> ns_per_elem
    for line in res.stdout.splitlines():
        if line.startswith("R,"):
            _, w, pat, ns, _ = line.split(",")
            data[(int(w), pat)] = float(ns)
    return data


def main():
    print(f"building with `{CC} -Os` ...", file=sys.stderr, flush=True)
    glibc = build_and_run(["-DBENCH_IMPL=0"])  # native glibc qsort (gold std)
    before = build_and_run(["-DBENCH_IMPL=1", "-DSMOOTHSORT_SPECIALIZE=0"])
    after = build_and_run(["-DBENCH_IMPL=1", "-DSMOOTHSORT_SPECIALIZE=1"])

    print(f"\n{CC} -Os   glibc qsort vs musl smoothsort before/after the switch")
    print("ns per element of sort time (lower is better)\n")

    for pat in PATTERNS:
        print(f"  pattern: {pat}")
        print(f"  {'width':>5} {'glibc':>9} {'before':>9} {'after':>9} {'speedup':>9}")
        print(f"  {'-'*5} {'-'*9} {'-'*9} {'-'*9} {'-'*9}")
        for w in WIDTHS:
            g = glibc.get((w, pat))
            b = before.get((w, pat))
            a = after.get((w, pat))
            spd = f"{b/a:.2f}x" if (b and a) else "-"
            tag = "" if w in SWITCH_SIZES else "  (generic)"
            print(f"  {w:>5} {g:>9.2f} {b:>9.2f} {a:>9.2f} {spd:>9}{tag}")
        print()


if __name__ == "__main__":
    main()
