#!/usr/bin/env python3
"""Lab4 load-PC analysis: Top-10 dcache-miss and MLC-miss load PCs per workload.

Reads the per-simpoint profiles written by Scarab's --load_prof_on
(<exp>.<config>.spec2017.rate_int_v2.<workload>.<simpoint>.loadprof.csv), combines the
top-3 simpoints of each workload with their SimPoint weights, and classifies each PC's
access pattern from its program-order byte-address deltas:

  constant   >50% of consecutive deltas are 0
  next_line  >50% of deltas are exactly +64 B (one cache line forward)
  stride     >50% of deltas equal one non-zero value d (reported as stride(d))
  indirect   >50% of accesses take their address from a value loaded by another load PC
             whose own pattern is stride/next_line (A[B[i]]), found by register dataflow
  unknown    none of the above (pointer chasing is noted as "unknown (ptr-chase)")

usage: analyze_loads.py <profiles_dir> <workloads_top_simp.json> <out_dir> [exp.config]
"""
import csv
import collections
import json
import os
import sys

prof_dir, top_json, out_dir = sys.argv[1:4]
prefix = sys.argv[4] if len(sys.argv) > 4 else "lab4_prof.baseline"
os.makedirs(out_dir, exist_ok=True)

weights = {}
top = json.load(open(top_json))["spec2017"]["rate_int_v2"]
for wl, d in top.items():
    sp = d.get("simpoints") or []
    tot = sum(s["weight"] for s in sp) or 1.0
    weights[wl] = {str(s["cluster_id"]): s["weight"] / tot for s in sp}

INT_FIELDS = ["acc", "dc_miss", "mlc_miss_req", "mlc_miss_op", "llc_miss_op", "uniq_addr", "uniq_line",
              "n_delta", "zero_delta", "delta64", "delta_other", "line_changes", "line_next", "n_with_prod",
              "self_prod"]


def load_workload(wl):
    """Weighted merge of all simpoint profiles of one workload -> {pc: merged dict}."""
    merged = {}
    found = []
    for sp, w in weights[wl].items():
        fn = os.path.join(prof_dir, f"{prefix}.spec2017.rate_int_v2.{wl}.{sp}.loadprof.csv")
        if not os.path.exists(fn):
            continue
        found.append(sp)
        for r in csv.DictReader(open(fn)):
            pc = r["pc"]
            m = merged.setdefault(pc, {k: 0.0 for k in INT_FIELDS} | {"deltas": collections.Counter(),
                                                                      "prods": collections.Counter(),
                                                                      "uniq_max": 0, "sp": set()})
            for k in INT_FIELDS:
                m[k] += w * float(r[k] or 0)
            for i in (1, 2, 3):
                if r[f"d{i}"]:
                    m["deltas"][int(r[f"d{i}"])] += w * float(r[f"c{i}"])
                if r[f"p{i}"]:
                    m["prods"][r[f"p{i}"]] += w * float(r[f"p{i}c"])
            m["uniq_max"] = max(m["uniq_max"], int(r["uniq_addr"]))
            m["sp"].add(sp)
    # rescale by the weight of the simpoints actually found
    wsum = sum(weights[wl][s] for s in found) or 1.0
    for m in merged.values():
        for k in INT_FIELDS:
            m[k] /= wsum
        for c in (m["deltas"], m["prods"]):
            for k in c:
                c[k] /= wsum
    return merged, found


def base_class(m, exclude_repeats=False):
    n = m["n_delta"]
    if exclude_repeats:
        n -= m["zero_delta"]
    if n < 1:
        return ("constant" if exclude_repeats else "unknown"), ""
    if not exclude_repeats and m["zero_delta"] / n > 0.5:
        return "constant", ""
    if m["delta64"] / n > 0.5:
        return "next_line", "+64B"
    if m["deltas"]:
        d, c = m["deltas"].most_common(1)[0]
        if c / n > 0.5:
            return "stride", f"{d:+d}B"
    return None, ""


def classify(pc, merged, cache, exclude_repeats=False):
    key = (pc, exclude_repeats)
    if key in cache:
        return cache[key]
    m = merged[pc]
    cls, detail = base_class(m, exclude_repeats)
    if cls is None:
        cls, detail = "unknown", ""
        acc = m["acc"] or 1.0
        for p, c in m["prods"].most_common():
            if c / acc <= 0.5:
                break
            if p == pc:
                continue
            pm = merged.get(p)
            if pm is not None and base_class(pm)[0] in ("stride", "next_line"):
                cls, detail = "indirect", f"idx load {p}"
                break
        if cls == "unknown" and acc and m["self_prod"] / acc > 0.5:
            detail = "ptr-chase"
        elif cls == "unknown" and m["prods"]:
            p, c = m["prods"].most_common(1)[0]
            if c / acc > 0.5:
                detail = f"addr from load {p}"
    cache[key] = (cls, detail)
    return cache[key]


def frac(a, b):
    return a / b if b else 0.0


summary_rows = []
pattern_share = collections.defaultdict(lambda: collections.Counter())
md = ["# Top-10 load PCs per workload (baseline golden_cove)\n",
      "Counts are SimPoint-weighted averages over the workload's top-3 simpoints (each a 10M-instruction "
      "region after 50M warmup). `uniq addr` is the number of distinct byte addresses the PC touched in one "
      "simpoint (weighted mean). Pattern rules: >50% of consecutive same-PC deltas must follow the pattern.\n",
      "Columns: `accesses` = retired executions of the load; `DC misses` = executions that missed the L1D "
      "(including those that merged into an outstanding miss); `MLC misses` = demand MLC-miss requests the PC "
      "created (a demand that merges into an in-flight prefetch is not counted); `LLC misses` = executions whose "
      "data came from DRAM; `uniq lines` = distinct 64B lines touched. `excl. repeats` re-classifies with zero "
      "deltas (repeated same-address accesses) removed; `top delta` is the most common byte delta and its share, "
      "plus the share of zero deltas when above 5%.\n"]
all_csv = []
for wl in sorted(weights):
    merged, found = load_workload(wl)
    if not merged:
        continue
    cache = {}
    tot_dc = sum(m["dc_miss"] for m in merged.values())
    tot_mlc = sum(m["mlc_miss_req"] for m in merged.values())
    for pc, m in merged.items():
        cls, _ = classify(pc, merged, cache)
        pattern_share[wl][("dc", cls)] += m["dc_miss"]
        pattern_share[wl][("mlc", cls)] += m["mlc_miss_req"]
    md.append(f"\n## {wl}  (simpoints: {', '.join(sorted(found))})\n")
    for level, key, tot in (("DCACHE", "dc_miss", tot_dc), ("MLC", "mlc_miss_req", tot_mlc)):
        ranked = sorted(merged.items(), key=lambda kv: -kv[1][key])[:10]
        cov = sum(m[key] for _, m in ranked)
        md.append(f"\n**Top-10 {level}-miss load PCs** — cover {100 * frac(cov, tot):.1f}% of "
                  f"{tot:,.0f} {level.lower()} load misses\n")
        md.append("| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |")
        md.append("|---|---|---|---|---|---|---|---|---|---|---|---|")
        for i, (pc, m) in enumerate(ranked, 1):
            cls, detail = classify(pc, merged, cache)
            if m["zero_delta"] / (m["n_delta"] or 1) > 0.05:
                c2, d2 = classify(pc, merged, cache, True)
                xr = c2 + (f" {d2}" if d2 and c2 != "unknown" else "")
            else:
                xr = "same"
            n = m["n_delta"] or 1
            if m["deltas"]:
                d, c = m["deltas"].most_common(1)[0]
                td = f"{d:+d} ({100 * c / n:.0f}%)"
            else:
                td = "-"
            if m["zero_delta"] / n > 0.05:
                td += f", 0 ({100 * m['zero_delta'] / n:.0f}%)"
            md.append(f"| {i} | `{pc}` | {m['acc']:,.0f} | {m['dc_miss']:,.0f} | {m['mlc_miss_req']:,.0f} | "
                      f"{m['llc_miss_op']:,.0f} | {m['uniq_addr']:,.0f} | {m['uniq_line']:,.0f} | {cls} | {detail} | {xr} | {td} |")
            all_csv.append({"workload": wl, "level": level, "rank": i, "pc": pc, "accesses": round(m["acc"]),
                            "dc_miss": round(m["dc_miss"]), "mlc_miss": round(m["mlc_miss_req"]),
                            "llc_miss": round(m["llc_miss_op"]), "uniq_addr": round(m["uniq_addr"]),
                            "uniq_line": round(m["uniq_line"]), "pattern": cls, "detail": detail, "pattern_excl_repeats": xr,
                            "top_delta": td, "share_of_level_misses": round(100 * frac(m[key], tot), 2)})
    summary_rows.append((wl, tot_dc, tot_mlc))

with open(os.path.join(out_dir, "top10_load_pcs.csv"), "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(all_csv[0].keys()))
    w.writeheader()
    w.writerows(all_csv)

classes = ["constant", "next_line", "stride", "indirect", "unknown"]
md.append("\n## Share of all load misses by pattern class (all PCs, not just top-10)\n")
md.append("| workload | DC misses | " + " | ".join(f"DC {c}" for c in classes) + " | MLC misses | " +
          " | ".join(f"MLC {c}" for c in classes) + " |")
md.append("|---" * (3 + 2 * len(classes)) + "|")
share_csv = []
for wl, tdc, tmlc in summary_rows:
    ps = pattern_share[wl]
    md.append(f"| {wl} | {tdc:,.0f} | " + " | ".join(f"{100 * frac(ps[('dc', c)], tdc):.0f}%" for c in classes) +
              f" | {tmlc:,.0f} | " + " | ".join(f"{100 * frac(ps[('mlc', c)], tmlc):.0f}%" for c in classes) + " |")
    share_csv.append({"workload": wl, "dc_miss": round(tdc), "mlc_miss": round(tmlc),
                      **{f"dc_{c}": round(100 * frac(ps[('dc', c)], tdc), 1) for c in classes},
                      **{f"mlc_{c}": round(100 * frac(ps[('mlc', c)], tmlc), 1) for c in classes}})
with open(os.path.join(out_dir, "pattern_share.csv"), "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(share_csv[0].keys()))
    w.writeheader()
    w.writerows(share_csv)

# how many of each workload's top-10 PCs fall in each class
md.append("\n## Pattern of the Top-10 PCs (count of PCs per class)\n")
md.append("| workload | " + " | ".join(f"DC {c}" for c in classes) + " | " + " | ".join(f"MLC {c}" for c in classes) + " |")
md.append("|---" * (1 + 2 * len(classes)) + "|")
top_counts = collections.defaultdict(collections.Counter)
for r in all_csv:
    top_counts[(r["workload"], r["level"])][r["pattern"]] += 1
for wl, _, _ in summary_rows:
    dc, ml = top_counts[(wl, "DCACHE")], top_counts[(wl, "MLC")]
    md.append(f"| {wl} | " + " | ".join(str(dc[c]) for c in classes) + " | " + " | ".join(str(ml[c]) for c in classes) + " |")
tot = {lvl: collections.Counter() for lvl in ("DCACHE", "MLC")}
for (wl, lvl), c in top_counts.items():
    tot[lvl].update(c)
md.append("| **all** | " + " | ".join(f"**{tot['DCACHE'][c]}**" for c in classes) + " | " +
          " | ".join(f"**{tot['MLC'][c]}**" for c in classes) + " |")
open(os.path.join(out_dir, "top10_load_pcs.md"), "w").write("\n".join(md) + "\n")
print(f"wrote {out_dir}/top10_load_pcs.md, top10_load_pcs.csv, pattern_share.csv ({len(summary_rows)} workloads)")
