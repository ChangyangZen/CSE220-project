#!/usr/bin/env python3
"""Geomean IPC speedups from the 'Markdown table for IPC' block printed by `./sci --visualize`.

The table holds sci's own SimPoint-weighted per-workload IPC (one column per config). This
script only divides each config's IPC by the baseline column and takes the geometric mean.

usage: ./sci --visualize <desc> | geomean.py <baseline_config> [extra_baseline.md]
  extra_baseline.md: an optional saved IPC table whose single column is used as the baseline
  when the piped table has no column for <baseline_config>.
"""
import math
import re
import sys

base_name = sys.argv[1]


def read_ipc_table(lines):
    rows, header, on = {}, None, False
    for ln in lines:
        if ln.strip() == "Markdown table for IPC:":
            on, header, rows = True, None, {}
            continue
        if not on or not ln.startswith("|"):
            if on and header and rows:
                on = False
            continue
        cells = [c.strip() for c in ln.strip().strip("|").split("|")]
        if header is None:
            # keep only the "<config> (IPC)" columns; sci also appends "<config> speedup vs ..." columns
            header = [re.sub(r"\s*\(IPC\)$", "", c) if c.endswith("(IPC)") else None for c in cells[1:]]
        elif not set(cells[0]) <= set("-: "):
            if cells[0] == "Avg":
                on = False
                continue
            rows[cells[0].split("/")[-1]] = {h: float(c) for h, c in zip(header, cells[1:]) if h}
    return header or [], rows


header, rows = read_ipc_table(sys.stdin.read().splitlines())
if base_name not in header and len(sys.argv) > 2:
    _, b = read_ipc_table(open(sys.argv[2]).read().splitlines())
    for wl, r in rows.items():
        if wl in b:
            r[base_name] = next(iter(b[wl].values()))
configs = [c for c in header if c and c != base_name]
wls = [wl for wl in rows if base_name in rows[wl]]

print(f"| workload | {base_name} IPC | " + " | ".join(configs) + " |")
print("|---" * (2 + len(configs)) + "|")
logs = {c: [] for c in configs}
for wl in wls:
    b = rows[wl][base_name]
    cells = []
    for c in configs:
        s = rows[wl][c] / b
        logs[c].append(math.log(s))
        cells.append(f"{100 * (s - 1):+.1f}%")
    print(f"| {wl} | {b:.3f} | " + " | ".join(cells) + " |")
print(f"| **geomean ({len(wls)})** | | " +
      " | ".join(f"**{100 * (math.exp(sum(v) / len(v)) - 1):+.2f}%**" if v else "-" for v in logs.values()) + " |")
