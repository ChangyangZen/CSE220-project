#!/usr/bin/env python3
"""Write the sci descriptors for one lab4-opt sweep.

usage: make_sweep.py <sweep.json>

<sweep.json>: {"experiment": "lab4opt_a", "binary": "scarab_63fc7eb-dirty_12",
               "note": "...", "workloads": "dev" | [..] | "all",
               "base": "<params shared by every config>",
               "configs": {"name": "<params overriding base; value DROP removes a flag>", ...}}

Writes scarab-infra/json/<experiment>.json (every config x workload: used for
--visualize) and <experiment>_bNN.json batch descriptors sharing the experiment name,
each holding at most MAX_SIMS concurrent SimPoint runs (sci's local runner would
otherwise start int(0.9*nproc) = 21, which nearly exhausted memory on gcc). Every config
must pass the storage ledger (budget.py) before anything is written.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import budget  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INFRA = os.environ.get("INFRA_DIR", os.path.join(REPO, "scarab-infra"))
SCARAB = os.environ.get("SCARAB_DIR", os.path.join(REPO, "scarab"))
# sci root (holds simulations/) and SPEC trace directory: set these for your machine.
ROOT_DIR = os.environ.get("SCI_ROOT_DIR", "/path/to/sci-root")
TRACES_DIR = os.environ.get("SCI_TRACES_DIR", "/path/to/traces")
MAX_SIMS = 12

SIMPOINTS = {  # top SimPoints per workload (lab4_final2 outputs)
    "deepsjeng_r": 3, "exchange2_r": 3, "gcc_r": 3, "gcc_r_2": 3, "gcc_r_3": 3, "gcc_r_4": 3,
    "gcc_r_5": 3, "leela_r": 3, "mcf_r": 3, "omnetpp_r": 2, "perlbench_r": 3, "perlbench_r_2": 3,
    "perlbench_r_3": 3, "x264_r": 3, "x264_r_2": 3, "x264_r_3": 3, "xalancbmk_r": 3, "xz_r": 3,
    "xz_r_2": 3, "xz_r_3": 3,
}
DEV = ["mcf_r", "omnetpp_r", "xalancbmk_r", "gcc_r_3", "xz_r", "perlbench_r_3"]
CHECK = ["deepsjeng_r", "x264_r"]

COUNTERS = [
    "IPC", "DCACHE_MISS", "MLC_MISS", "L1_MISS", "Periodic_Instructions",
    "PREF_DCACHE_TOTAL_USED", "DCACHE_PREF_LATE", "MLC_PREF_HIT", "MLC_PREF_UNIQUE_HIT", "MLC_PREF_LATE",
    "PREF_DL0REQ_QUEUE_SENTREQ", "PREF_UMLC_REQ_QUEUE_SENTREQ", "PREF_UL1REQ_QUEUE_SENTREQ",
    "PREF_DL0REQ_QUEUE_FULL", "PREF_UMLC_REQ_QUEUE_FULL", "PREF_DL0REQ_SEND_QUEUE_STALL",
    "PREF_UMLC_REQ_SEND_QUEUE_STALL",
    "IPCP_ISSUE_GS", "IPCP_ISSUE_CS", "IPCP_ISSUE_CPLX", "IPCP_ISSUE_NL",
    "IPCP_USEFUL_GS", "IPCP_USEFUL_CS", "IPCP_USEFUL_CPLX", "IPCP_USEFUL_NL", "IPCP_SHADOW_ISSUE",
    "IPCP_ATTEMPT", "IPCP_Q_MATCH", "IPCP_Q_REJECT", "IPCP_RR_FILTER", "IPCP_RR_SUPPRESS_REJ",
    "IPCP_RR_SUPPRESS_SHADOW", "IPCP_SHADOW_DUP", "IPCP_DIR_VICTIM", "IPCP_LATE_GS", "IPCP_LATE_CS",
    "IPCP_LEAD_UP", "IPCP_LEAD_DOWN", "IPCP_LEAD_GS_SUM", "IPCP_LEAD_CS_SUM",
    "SPP_ISSUE_NEAR", "SPP_ISSUE_FAR", "SPP_ATTEMPT", "SPP_Q_MATCH", "SPP_Q_REJECT", "SPP_FILTER_HIT",
    "SPP_FILTER_STALE", "SPP_REJECT_CREDIT",
    "TMP_L0_ISSUE", "TMP_META_INSERT", "TMP_ATTEMPT", "TMP_Q_MATCH", "TMP_Q_REJECT",
    "TMP_ISSUE_D1", "TMP_ISSUE_D2", "TMP_ISSUE_D3", "TMP_ISSUE_D4", "TMP_RT_REPLACE", "TMP_RT_STALE",
    "TMP_RT_STALE_REFS", "TMP_STALE_ISSUE", "TMP_TRAIN_SKIP", "TMP_SKIP_TRIG",
]


def descriptor(exp, binary, note, workloads, configs):
    return {
        "descriptor_type": "simulation",
        "architecture": "golden_cove",
        "experiment": exp,
        "workload_manager": "manual",
        "root_dir": ROOT_DIR,
        "application_dir": "/home/$USER/applications",
        "scarab_path": SCARAB,
        "scarab_build": "opt",
        "traces_dir": TRACES_DIR,
        "top_simpoint": True,
        "_simulations": note,
        "simulations": [{"suite": "spec2017", "subsuite": "rate_int_v2", "workload": workloads,
                         "cluster_id": None, "simulation_type": "memtrace", "warmup": None}],
        "_configurations": f"lab4-opt (scarab/), binary {binary}; source patch "
                           f"patches/scarab/{binary}.patch",
        "configurations": {n: {"params": p, "binary": binary, "slurm_options": "", "memory_overhead_mb": 512}
                           for n, p in configs.items()},
        "visualize": {"baseline": next(iter(configs)), "configs": list(configs), "counters": COUNTERS},
        "mem": {"collection_baseline": None, "fallback_mb": 16384},
        "collect_stats": {"configs": None},
    }


def merge(base, extra):
    """Config params = base with each of extra's flags overriding (value DROP removes it)."""
    out = {}
    for src in (base, extra):
        toks = src.split()
        for i in range(0, len(toks), 2):
            k, v = toks[i], toks[i + 1]
            assert k.startswith("--"), f"bad param token {k!r} in {src!r}"
            if v == "DROP":
                out.pop(k, None)
            else:
                out[k] = v
    return " ".join(f"{k} {v}" for k, v in out.items())


def groups(workloads):
    """Split workloads into groups of at most MAX_SIMS SimPoints (first fit, input order)."""
    out = []
    for w in workloads:
        for g in out:
            if sum(SIMPOINTS[x] for x in g) + SIMPOINTS[w] <= MAX_SIMS:
                g.append(w)
                break
        else:
            out.append([w])
    return out


def main():
    spec = json.load(open(sys.argv[1]))
    exp, binary = spec["experiment"], spec["binary"]
    wl = spec.get("workloads", "dev")
    workloads = DEV if wl == "dev" else CHECK if wl == "check" else list(SIMPOINTS) if wl == "all" else wl
    configs = {n: merge(spec["base"], extra) for n, extra in spec["configs"].items()}

    over = []
    for n, p in configs.items():
        total = sum(r[3] for r in budget.ledger(budget.parse(p)))
        print(f"  {n:12s} {total:>8,} B  margin {budget.LIMIT - total:>7,}")
        if total > budget.LIMIT:
            over.append(n)
    if over:
        sys.exit(f"over budget, nothing written: {over}")

    note = spec.get("note", "")
    json.dump(descriptor(exp, binary, note, workloads, configs), open(f"{INFRA}/json/{exp}.json", "w"), indent=2)
    batches = []
    for g in groups(workloads):
        per = max(1, MAX_SIMS // sum(SIMPOINTS[w] for w in g))
        names = list(configs)
        for i in range(0, len(names), per):
            batches.append((g, {n: configs[n] for n in names[i:i + per]}))
    for i, (g, cfgs) in enumerate(batches, 1):
        d = descriptor(exp, binary, f"{note} [batch {i}/{len(batches)}]", g, cfgs)
        json.dump(d, open(f"{INFRA}/json/{exp}_b{i:02d}.json", "w"), indent=2)
    sims = sum(SIMPOINTS[w] for w in workloads) * len(configs)
    print(f"{exp}: {len(configs)} configs x {len(workloads)} workloads = {sims} sims in {len(batches)} batches")


if __name__ == "__main__":
    main()
