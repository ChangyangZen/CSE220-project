#!/usr/bin/env python3
"""Hardware storage ledger for a Lab4 configuration, from its Scarab parameter string.

Every structure is charged at the packed field widths the simulator stores and compares
(see the budget comments at the top of pref_ipcp.c / pref_spp.c / pref_tmp.c and
analysis/BUDGET.md). Statistics used only for evaluation (the *_STAT counters, rr_why,
diag_tgt, diag_rejected) are not predictor state and are not charged. Any state a decision
reads is charged. Exit status 1 when the total exceeds the 262,144 B limit.

usage: budget.py "<params>"            one configuration
       budget.py --descriptor <json>   every configuration of a sci descriptor
"""
import json
import math
import re
import shlex
import sys

LIMIT = 262_144

# defaults from src/prefetcher/pref_lab4.param.def
DEFAULTS = {
    "ipcp_ip_table_bits": 8, "ipcp_cspt_bits": 9, "ipcp_rst_n": 16, "ipcp_rr_n": 256,
    "ipcp_lead_ctrl": 0,
    "spp_st_n": 256, "spp_pt_bits": 9, "spp_filter_n": 1024,
    "tmp_sets": 4096, "tmp_ways": 12, "tmp_tu_n": 256, "tmp_l0_sets": 0,
    "tmp_fix_rt": 0, "tmp_skip_ipcp": 1, "tmp_skip_mode": 1,
    "pref_num_dcache_prefetchers": 0, "pref_num_mlc_prefetchers": 0,
    "pref_dcache_prefetchers": "", "pref_mlc_prefetchers": "",
}


def parse(params):
    p = dict(DEFAULTS)
    toks = shlex.split(params)
    i = 0
    while i < len(toks):
        k = toks[i][2:]
        if "=" in k:
            k, v = k.split("=", 1)
            i += 1
        else:
            v = toks[i + 1]
            i += 2
        p[k] = v
    for k, v in list(p.items()):
        if isinstance(v, str) and re.fullmatch(r"-?\d+", v):
            p[k] = int(v)
    return p


def instances(p):
    """[(type, level)] from the per-level prefetcher lists."""
    out = []
    for lvl in ("dcache", "mlc"):
        lst = str(p.get(f"pref_{lvl}_prefetchers", "") or "")
        n = int(p.get(f"pref_num_{lvl}_prefetchers", 0) or 0)
        toks = [t for t in lst.split(",") if t]
        types = [t[5:].lower() for t in toks if t.startswith("TYPE_")][:n]
        out += [(t, lvl) for t in types]
    return out


def ledger(p):
    rows = []

    def add(name, entries, bits, note):
        rows.append((name, entries, bits, math.ceil(entries * bits / 8), note))

    for typ, lvl in instances(p):
        tag = f"{typ.upper()}@{lvl.upper()}"
        if typ == "ipcp":
            add(f"{tag} IP table", 1 << p["ipcp_ip_table_bits"], 55,
                "valid 1, tag 10, last line 24, stride 7, conf 2, sig 9, stream 1, dir 1")
            add(f"{tag} complex-stride table", 1 << p["ipcp_cspt_bits"], 9, "stride 7, conf 2")
            add(f"{tag} region stream table", p["ipcp_rst_n"], 84,
                "valid 1, region tag 30, bitmap 32, count 6, dir 5, last off 5, lru 4, dense 1")
            add(f"{tag} recent-request filter", p["ipcp_rr_n"], 18, "valid 1, tag 16, level 1")
            add(f"{tag} accuracy tracker", 1024, 18, "tag 14, class 3, shadow 1")
            add(f"{tag} class counters", 4, 35, "2 x 16 b counts + 3 b scale")
            if p["ipcp_lead_ctrl"]:
                add(f"{tag} lead controller", 2, 38, "attempts 9, rejects 9, timely 9, late 9, state 2")
        elif typ == "spp":
            add(f"{tag} signature table", p["spp_st_n"], 43, "valid 1, page tag 16, last off 6, sig 12, lru 8")
            add(f"{tag} pattern table", 1 << p["spp_pt_bits"], 48, "c_sig 4, 4 x (delta 7 + count 4)")
            add(f"{tag} prefetch filter", p["spp_filter_n"], 12, "tag 10, valid 1, useful 1")
            add(f"{tag} global history + accuracy", 1, 8 * 33 + 20, "8 x 33 b + 2 x 10 b")
        elif typ == "tmp":
            sets = p["tmp_l0_sets"] or p["tmp_sets"] if lvl == "dcache" else p["tmp_sets"]
            add(f"{tag} correlation table", sets * p["tmp_ways"], 40,
                f"{sets} sets x {p['tmp_ways']} ways: tag 10, region ptr 6, low line 20, conf 2, rrpv 2")
            add(f"{tag} region table", 64, 29, "valid 1, line addr >> 20: 22, lru 6")
            add(f"{tag} training unit", p["tmp_tu_n"], 59, "valid 1, PC tag 16, last line 42")
            if p["tmp_fix_rt"]:
                add(f"{tag} region reference counts", 64, 16, "live correlations per slot (<= 49,152)")
            if lvl == "dcache" and p["tmp_skip_ipcp"] and p["tmp_skip_mode"] == 2:
                add(f"{tag} IPCP trigger-coverage bit", 1, 8, "1 b signal, charged as 1 B")
        else:
            raise SystemExit(f"no ledger for prefetcher type {typ}")
    return rows


def report(name, params, out=sys.stdout):
    rows = ledger(parse(params))
    total = sum(r[3] for r in rows)
    print(f"### {name}\n", file=out)
    print("| structure | entries x bits | bytes | fields |\n|---|---:|---:|---|", file=out)
    for n, e, b, by, note in rows:
        print(f"| {n} | {e:,} x {b} | {by:,} | {note} |", file=out)
    ok = total <= LIMIT
    print(f"| **total** | | **{total:,}** | {'OK' if ok else 'OVER'}: margin {LIMIT - total:,} B of {LIMIT:,} |\n",
          file=out)
    return total, ok


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--descriptor":
        d = json.load(open(sys.argv[2]))
        bad = []
        for name, cfg in d["configurations"].items():
            total, ok = report(name, cfg["params"])
            if not ok:
                bad.append(name)
        if bad:
            print("OVER BUDGET: " + ", ".join(bad))
            sys.exit(1)
    elif len(sys.argv) == 2:
        _, ok = report("config", sys.argv[1])
        sys.exit(0 if ok else 1)
    else:
        print(__doc__)
        sys.exit(2)


if __name__ == "__main__":
    main()
