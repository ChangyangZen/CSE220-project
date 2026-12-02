#!/usr/bin/env python3
"""Per-level prefetch metrics from the 'Markdown table for <counter>' blocks of `./sci --visualize`.

Reads only sci's SimPoint-weighted per-workload counter tables (user-approved 2026-11-13, like
geomean.py) and divides them. Writes two markdown tables (DCACHE, MLC) with the same IPC columns.

  misses (MPKI)  = demand misses at that level / (Periodic_Instructions / 1000)
  coverage       = (baseline misses - final misses) / baseline misses
  accuracy       = (timely used + late) / prefetches sent to that level
  timeliness     = timely used / (timely used + late)

  DCACHE: misses DCACHE_MISS, timely used PREF_DCACHE_TOTAL_USED (first demand hit on a prefetched
          L1D line), late DCACHE_PREF_LATE (demand merged into an in-flight L1D prefetch), sent
          PREF_DL0REQ_QUEUE_SENTREQ (IPCP + TMP requests issued).
  MLC:    misses MLC_MISS, timely used MLC_PREF_UNIQUE_HIT, late MLC_PREF_LATE, sent
          PREF_UMLC_REQ_QUEUE_SENTREQ (SPP requests issued). golden_cove's caches are exclusive, so
          L1D-destined prefetches never insert at the MLC: these counters are SPP's alone.

usage: level_metrics.py <base_visualize.txt> <base_config> <final_visualize.txt> <final_config> [<more.txt> <config> ...]
"""
import math
import re
import sys


def read_tables(path):
    """{counter: {workload: {config: value}}} from every 'Markdown table for X:' block."""
    out, counter, header = {}, None, None
    for ln in open(path).read().splitlines():
        m = re.fullmatch(r"Markdown table for (.+):", ln.strip())
        if m:
            counter, header = m.group(1), None
            out[counter] = {}
            continue
        if counter is None or not ln.startswith("|"):
            continue
        cells = [c.strip() for c in ln.strip().strip("|").split("|")]
        if header is None:
            suffix = f"({counter})"
            header = [c[: -len(suffix)].strip() if c.endswith(suffix) else None for c in cells[1:]]
            continue
        if set(cells[0]) <= set("-: "):
            continue
        if cells[0] == "Avg":
            counter = None
            continue
        out[counter][cells[0].split("/")[-1]] = {h: float(v) for h, v in zip(header, cells[1:]) if h}
    return out


base_path, base_cfg = sys.argv[1:3]
B = read_tables(base_path)
# one or more <final_visualize.txt> <final_config> pairs, e.g. one sweep per workload subset;
# each workload is taken from the first pair that has it
F, fin_cfg = {}, "final"
for fin_path, cfg in zip(sys.argv[3::2], sys.argv[4::2]):
    for counter, rows in read_tables(fin_path).items():
        for wl, vals in rows.items():
            if cfg in vals:
                F.setdefault(counter, {}).setdefault(wl, {"final": vals[cfg]})


def b(counter, wl):
    return B[counter][wl][base_cfg]


def f(counter, wl):
    return F[counter][wl][fin_cfg]


def pct(x):
    return "–" if x is None else f"{100 * x:.0f}%"


def ratio(n, d, min_d=1.0):
    return n / d if d >= min_d else None


LEVELS = {
    "DCACHE": dict(miss="DCACHE_MISS", used="PREF_DCACHE_TOTAL_USED", late="DCACHE_PREF_LATE",
                   sent="PREF_DL0REQ_QUEUE_SENTREQ", name="L1D"),
    "MLC": dict(miss="MLC_MISS", used="MLC_PREF_UNIQUE_HIT", late="MLC_PREF_LATE",
                sent="PREF_UMLC_REQ_QUEUE_SENTREQ", name="MLC"),
}
wls = sorted(F["IPC"])
for level, c in LEVELS.items():
    print(f"### {level}\n")
    print(f"| Workload | IPC base | IPC final | Speedup | {c['name']} MPKI base | {c['name']} MPKI final | "
          f"Coverage | Accuracy | Timeliness |")
    print("| --- | " + " | ".join(["---:"] * 8) + " |")
    logs, cols = [], {"mb": [], "mf": [], "cov": [], "acc": [], "tim": []}
    for wl in wls:
        ib, i_f = b("IPC", wl), f("IPC", wl)
        logs.append(math.log(i_f / ib))
        kb = b("Periodic_Instructions", wl) / 1000.0
        kf = f("Periodic_Instructions", wl) / 1000.0
        mb, mf = b(c["miss"], wl) / kb, f(c["miss"], wl) / kf
        used, late, sent = f(c["used"], wl), f(c["late"], wl), f(c["sent"], wl)
        # a level with essentially no misses (< 0.01 MPKI) has no meaningful coverage
        cov = (mb - mf) / mb if mb >= 0.01 else None
        acc = ratio(used + late, sent, 50)
        tim = ratio(used, used + late, 50)
        for k, v in (("mb", mb), ("mf", mf), ("cov", cov), ("acc", acc), ("tim", tim)):
            if v is not None:
                cols[k].append(v)
        print(f"| {wl} | {ib:.3f} | {i_f:.3f} | {100 * (i_f / ib - 1):+.1f}% | {mb:.2f} | {mf:.2f} | "
              f"{pct(cov)} | {pct(acc)} | {pct(tim)} |")
    mean = lambda v: sum(v) / len(v)
    print(f"| **Mean** | | | **{100 * (math.exp(mean(logs)) - 1):+.2f}%** (geomean) | {mean(cols['mb']):.2f} | "
          f"{mean(cols['mf']):.2f} | {pct(mean(cols['cov']))} | {pct(mean(cols['acc']))} | {pct(mean(cols['tim']))} |\n")
