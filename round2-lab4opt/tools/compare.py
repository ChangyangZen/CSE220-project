#!/usr/bin/env python3
"""Paired comparison of lab4-opt configs across sweeps.

Reads only the per-workload, SimPoint-weighted values that `./sci --visualize <exp>`
writes to $SIM_ROOT/<exp>/aggregates.json (default ~/simulations; full precision; the printed markdown
tables round IPC to ~5 digits). Nothing is re-aggregated: this script divides sci's
workload values and takes geometric means of the ratios.

usage: compare.py --base EXP:CFG [--workloads dev|check|all|w1,w2] [--diag] [--traffic]
                  EXP[:CFG,CFG] ...
  Every listed config is compared with --base on the workloads all of them have, and with
  the two references: Golden Cove (lab4_final:base) and the incumbent (lab4_final2:final,
  binary dirty_11).
"""
import argparse
import json
import math
import os

SIMS = os.environ.get("SIM_ROOT", os.path.expanduser("~/simulations"))
GC = ("lab4_final", "base")
INC = ("lab4_final2", "final")
DEV = ["mcf_r", "omnetpp_r", "xalancbmk_r", "gcc_r_3", "xz_r", "perlbench_r_3"]
CHECK = ["deepsjeng_r", "x264_r"]
PFX = "spec2017/rate_int_v2/"

_cache = {}


def agg(exp):
    if exp not in _cache:
        _cache[exp] = json.load(open(f"{SIMS}/{exp}/aggregates.json"))["aggregates"]
    return _cache[exp]


def val(exp, cfg, counter, wl):
    a = agg(exp)
    key = counter if counter in a else f"{counter}_count"
    if key not in a or cfg not in a[key]:
        return None
    return a[key][cfg].get(PFX + wl)


def configs_of(exp):
    return list(agg(exp)["IPC"].keys())


def gmean(xs):
    return math.exp(sum(math.log(x) for x in xs) / len(xs)) if xs else float("nan")


def pct(x):
    return f"{100 * (x - 1):+.2f}%"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", required=True)
    ap.add_argument("--workloads", default=None)
    ap.add_argument("--diag", action="store_true", help="per-KI diagnostic counters")
    ap.add_argument("--traffic", action="store_true", help="per-KI miss/traffic/timeliness counters")
    ap.add_argument("sets", nargs="+")
    a = ap.parse_args()

    base = tuple(a.base.split(":"))
    cols = []
    for s in a.sets:
        exp, _, cfgs = s.partition(":")
        for c in (cfgs.split(",") if cfgs else configs_of(exp)):
            if (exp, c) != base:
                cols.append((exp, c))
    allw = [k[len(PFX):] for k in agg(base[0])["IPC"][base[1]] if k.startswith(PFX)]
    want = (DEV if a.workloads == "dev" else CHECK if a.workloads == "check" else
            a.workloads.split(",") if a.workloads and a.workloads != "all" else allw)
    wls = [w for w in want if val(*base, "IPC", w) is not None and
           all(val(e, c, "IPC", w) is not None for e, c in cols)]
    missing = [w for w in want if w not in wls]

    name = lambda ec: ec[1] if ec[0] == base[0] else f"{ec[0]}:{ec[1]}"
    print(f"### IPC vs {name(base)} (paired, unrounded sci aggregates)\n")
    if missing:
        print(f"_missing for some config, excluded: {', '.join(missing)}_\n")
    print(f"| workload | {name(base)} IPC | " + " | ".join(name(c) for c in cols) + " |")
    print("|---|---:|" + "---:|" * len(cols))
    ratios = {c: [] for c in cols}
    for w in wls:
        b = val(*base, "IPC", w)
        cells = []
        for c in cols:
            r = val(*c, "IPC", w) / b
            ratios[c].append(r)
            cells.append(pct(r))
        print(f"| {w} | {b:.4f} | " + " | ".join(cells) + " |")
    print(f"| **geomean ({len(wls)})** | | " + " | ".join(f"**{pct(gmean(ratios[c]))}**" for c in cols) + " |")
    print("| largest regression | | " + " | ".join(
        (lambda i: f"{pct(ratios[c][i])} {wls[i]}")(min(range(len(wls)), key=lambda i: ratios[c][i]))
        for c in cols) + " |")

    def ref_row(ref, label):
        have = [w for w in wls if val(*ref, "IPC", w) is not None]
        cells = []
        for c in [base] + cols:
            rs = [val(*c, "IPC", w) / val(*ref, "IPC", w) for w in have]
            cells.append(pct(gmean(rs)))
        print(f"| vs {label} ({len(have)}) | " + " | ".join(cells) + " |")

    print(f"\n| geomean | {name(base)} | " + " | ".join(name(c) for c in cols) + " |")
    print("|---|---:|" + "---:|" * len(cols))
    ref_row(GC, "Golden Cove")
    ref_row(INC, "dirty_11")

    def per_ki(c, counter, w):
        v, ins = val(*c, counter, w), val(*c, "Periodic_Instructions", w)
        return None if v is None or not ins else 1000 * v / ins

    def counter_table(title, rows):
        print(f"\n### {title} (per 1000 instructions, mean over the {len(wls)} workloads)\n")
        print(f"| counter | {name(base)} | " + " | ".join(name(c) for c in cols) + " |")
        print("|---|---:|" + "---:|" * len(cols))
        for counter in rows:
            cells = []
            for c in [base] + cols:
                xs = [per_ki(c, counter, w) for w in wls]
                cells.append("-" if any(x is None for x in xs) else f"{sum(xs) / len(xs):.3f}")
            if any(x != "-" for x in cells):
                print(f"| {counter} | " + " | ".join(cells) + " |")

    if a.traffic:
        counter_table("Misses, traffic, timeliness", [
            "DCACHE_MISS", "MLC_MISS", "L1_MISS", "PREF_DCACHE_TOTAL_USED", "DCACHE_PREF_LATE",
            "MLC_PREF_UNIQUE_HIT", "MLC_PREF_LATE", "PREF_DL0REQ_QUEUE_SENTREQ", "PREF_UMLC_REQ_QUEUE_SENTREQ",
            "PREF_UL1REQ_QUEUE_SENTREQ", "PREF_DL0REQ_QUEUE_FULL", "PREF_UMLC_REQ_QUEUE_FULL",
            "PREF_DL0REQ_SEND_QUEUE_STALL", "PREF_UMLC_REQ_SEND_QUEUE_STALL"])
    if a.diag:
        counter_table("Predictor diagnostics", [
            "IPCP_ATTEMPT", "IPCP_Q_MATCH", "IPCP_Q_REJECT", "IPCP_RR_FILTER", "IPCP_RR_SUPPRESS_REJ",
            "IPCP_RR_SUPPRESS_SHADOW", "IPCP_SHADOW_ISSUE", "IPCP_SHADOW_DUP", "IPCP_DIR_VICTIM",
            "IPCP_ISSUE_GS", "IPCP_ISSUE_CS", "IPCP_USEFUL_GS", "IPCP_USEFUL_CS", "IPCP_LATE_GS", "IPCP_LATE_CS",
            "IPCP_LEAD_UP", "IPCP_LEAD_DOWN", "SPP_ATTEMPT", "SPP_Q_MATCH", "SPP_Q_REJECT", "SPP_FILTER_HIT",
            "SPP_FILTER_STALE", "SPP_REJECT_CREDIT", "TMP_L0_ISSUE", "TMP_ATTEMPT", "TMP_Q_MATCH", "TMP_Q_REJECT",
            "TMP_ISSUE_D1", "TMP_ISSUE_D2", "TMP_ISSUE_D3", "TMP_ISSUE_D4", "TMP_META_INSERT", "TMP_RT_REPLACE",
            "TMP_RT_STALE", "TMP_RT_STALE_REFS", "TMP_STALE_ISSUE", "TMP_TRAIN_SKIP", "TMP_SKIP_TRIG"])


if __name__ == "__main__":
    main()
