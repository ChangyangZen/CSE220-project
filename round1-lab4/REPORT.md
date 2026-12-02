# Lab 4: prefetching for SPEC2017 rate_int (top-3 simpoints)

Baseline: `golden_cove` (48KB L1D, 2MB MLC, 3MB exclusive LLC, DDR4; LLC stream prefetcher only).
Every number below comes from `./sci` runs (50M-instruction warmup + 10M measured per simpoint;
sci's SimPoint-weighted IPC per workload). Geomeans are over sci's per-workload IPC
(`analysis/tools/geomean.py` only divides sci's IPC columns and takes the geometric mean).

Source: worktree `/path/to/CSE220-project/scarab`, branch `lab4` (uncommitted). Each simulated binary's
source is saved as `analysis/patches/scarab_63fc7eb-dirty_N.patch`; the final design is `dirty_11`.

**Summary.** The final design adds three prefetchers using 253.2 KB of metadata:
- an IPCP-style per-PC stride/stream prefetcher at the L1D;
- a PC-localized temporal prefetcher (TMP) at the L1D, for the irregular loads IPCP cannot cover;
- an SPP-style signature prefetcher at the MLC.

On all 20 workloads it improves geomean IPC over golden_cove by **+10.71%**, and no
workload slows down. On the 6-workload development set used for tuning, the gain is +25.6%.

## 1. Load-PC analysis (baseline, no extra prefetchers)

Method: an analysis-only profiler (`--load_prof_on 1`, off by default) observes every retired
load in program order during the measured 10M instructions of each simpoint. Per load PC it records:
- executions;
- L1D misses and MLC/LLC misses;
- byte-address deltas between consecutive executions;
- the set of unique addresses;
- which load produced its address register (register dataflow taint, used to find A[B[i]]).

The profiler has no timing effect: baseline IPC is identical with it on and off.
`analysis/tools/analyze_loads.py` merges the 3 simpoints using their weights and classifies each
PC with the >50% rule:

| class | rule (>50% of the PC's consecutive accesses) |
|---|---|
| constant | delta 0 |
| next_line | delta exactly +64 B |
| stride | one non-zero delta d |
| indirect | address comes from a value loaded by another PC that is itself stride/next_line (A[B[i]]) |
| unknown | none of the above (pointer chasing is tagged `ptr-chase`) |

The full per-workload tables are in `analysis/results/top10_load_pcs.md` / `.csv`. There is a
Top-10 by L1D misses and a Top-10 by MLC misses for each workload, with these columns:
- accesses;
- misses at each level;
- unique addresses and unique lines;
- pattern;
- dominant delta.

Other outputs:
- `pattern_share.csv`: per-class miss shares over all PCs.
- `analysis/profiles/*.loadaddr.csv`: the first 256 addresses of each workload's top PCs.

### 1.1 Findings

How many of each workload's Top-10 PCs fall into each class:

| workload | DC constant | DC next_line | DC stride | DC indirect | DC unknown | MLC constant | MLC next_line | MLC stride | MLC indirect | MLC unknown |
|---|---|---|---|---|---|---|---|---|---|---|
| deepsjeng_r | 0 | 0 | 0 | 0 | 10 | 3 | 0 | 1 | 0 | 6 |
| exchange2_r | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 2 |
| gcc_r | 0 | 6 | 2 | 0 | 2 | 0 | 0 | 1 | 0 | 9 |
| gcc_r_2 | 0 | 2 | 1 | 0 | 7 | 0 | 0 | 0 | 0 | 10 |
| gcc_r_3 | 0 | 0 | 5 | 0 | 5 | 1 | 0 | 3 | 0 | 6 |
| gcc_r_4 | 0 | 4 | 3 | 1 | 2 | 0 | 3 | 4 | 2 | 1 |
| gcc_r_5 | 0 | 7 | 3 | 0 | 0 | 0 | 6 | 1 | 1 | 2 |
| leela_r | 0 | 0 | 7 | 0 | 3 | 0 | 0 | 2 | 0 | 8 |
| mcf_r | 0 | 0 | 7 | 2 | 1 | 0 | 0 | 8 | 2 | 0 |
| omnetpp_r | 0 | 0 | 0 | 0 | 10 | 1 | 0 | 0 | 0 | 9 |
| perlbench_r | 0 | 0 | 0 | 0 | 10 | 0 | 0 | 0 | 0 | 10 |
| perlbench_r_2 | 1 | 0 | 0 | 0 | 9 | 0 | 0 | 5 | 1 | 4 |
| perlbench_r_3 | 1 | 0 | 3 | 0 | 6 | 5 | 0 | 2 | 1 | 2 |
| x264_r | 0 | 0 | 10 | 0 | 0 | 0 | 0 | 9 | 0 | 1 |
| x264_r_2 | 0 | 0 | 10 | 0 | 0 | 0 | 0 | 9 | 0 | 1 |
| x264_r_3 | 0 | 0 | 10 | 0 | 0 | 0 | 0 | 8 | 0 | 2 |
| xalancbmk_r | 0 | 0 | 5 | 0 | 5 | 0 | 0 | 0 | 2 | 8 |
| xz_r | 1 | 0 | 3 | 0 | 6 | 0 | 0 | 4 | 0 | 6 |
| xz_r_2 | 0 | 0 | 3 | 0 | 7 | 0 | 0 | 1 | 0 | 9 |
| xz_r_3 | 0 | 0 | 3 | 1 | 6 | 0 | 0 | 1 | 1 | 8 |
| **all** | **3** | **19** | **75** | **4** | **91** | **10** | **9** | **59** | **10** | **104** |

(exchange2_r has essentially no load misses: its working set fits in the L1D, so its Top-10 lists hold only two PCs with zero weighted misses.)

What the tables show:

- **Two classes dominate: stride and unknown.** Constant, next_line and indirect together cover
  only 26 of the 192 L1D Top-10 PCs and 29 of the 192 MLC Top-10 PCs.
- **Regular, stride-dominated workloads** are a large share of the miss volume. A per-PC stride
  prefetcher should cover these.
  - **mcf_r.** Four PCs stride +72 B over about 100K unique lines each per simpoint; each access
    touches a new line, which is the arc array walk. Three more stride −216 B / −104 B. Stride PCs
    cause 69% of L1D misses and 88% of MLC misses.
  - **gcc_r_3.** The top PCs stride +40 B over about 18.8K lines. They cause 80% of L1D misses and
    86% of MLC misses.
  - **x264_r.** Byte-granular +1 B loops cause 90–96% of misses.
  - **xalancbmk_r.** +2 B string scans cause 49% of L1D misses.
  - **leela_r.** 53% of L1D misses are stride.
- **Irregular workloads are dominated by unknown.** In nearly all of these, the missing load takes
  its address from another load whose own pattern is irregular. These are pointer dereferences in
  linked structures, trees and hash chains, so a stride prefetcher cannot help.
  - omnetpp_r: 86% / 89% of L1D / MLC misses.
  - perlbench_r: 79% / 85%.
  - deepsjeng_r: 93% / 98%.
  - xz_r: 57–68% of L1D misses and 94–96% of MLC misses.
  - xalancbmk_r: 78% of MLC misses.

  Their unique-line counts are small enough that the same miss sequences recur within a simpoint:
  - omnetpp_r's top PCs touch about 7K lines for about 15K misses each;
  - xz_r's top MLC PC touches 18K lines for 27K L1D misses.

  This is what a temporal (address-correlation) prefetcher exploits.
- **indirect A[B[i]] is real but small.** It matters in three workloads:
  - mcf_r: 2 of the Top-10, with 19% of L1D misses. These touch only 4.7K–6.3K lines, far fewer
    than their 100K accesses.
  - gcc_r_4: 14% of L1D misses and 29% of MLC misses.
  - xalancbmk_r: 16% of MLC misses.
- **next_line appears only in gcc.** In gcc_r, gcc_r_2, gcc_r_4 and gcc_r_5, line-sequential
  sweeps (+64 B) are 8–32% of L1D or MLC misses.
- **constant matters only in perlbench_r_3.** Its top PC repeats the same address 58% of the
  time, yet it misses 12K times over 6K lines. Under "excl. repeats", its non-repeated accesses
  are irregular.

Design consequences:
1. Put a confident per-PC stride/stream prefetcher at the L1D. This covers mcf, gcc_r_3, x264,
   the +40/+72 B strides and the next-line sweeps.
2. Give the remaining irregular PCs a temporal prefetcher that learns per-PC miss successions.
   Keep stride PCs out of it, so its table is not filled with entries it does not need.
3. Add a page-local delta prefetcher at the MLC for the patterns the L1D misses.

## 2. Design

All three prefetchers use the existing `pref_table.def` hooks. They issue only through
`pref_addto_dest_req_queue`, so every prefetch is a real `new_mem_req`. Code:
- `src/prefetcher/pref_ipcp.c`
- `src/prefetcher/pref_tmp.c`
- `src/prefetcher/pref_spp.c`
- parameters in `pref_lab4.param.def`

```
 load (PC, line) ──► L1D ──hit/miss/pref-hit──► IPCP (stride / stream / complex / next-line) ──► L1D fills
                       │                          │ "PC covered?" (confident stride or stream entry)
                       └──miss/pref-hit──────────► TMP (skips covered PCs; B→A successor table) ──► L1D fills
                     MLC ──demand access────────► SPP (4KB-page delta signatures, lookahead) ──► MLC fills
```

Final flags (on top of `golden_cove`):

```
--pref_num_dcache_prefetchers 2 --pref_dcache_prefetchers TYPE_IPCP,DEST_DCACHE,TYPE_TMP,DEST_DCACHE
--pref_dl0_fill_dcache 1 --ipcp_gs_degree 16 --ipcp_cs_degree 8 --ipcp_cplx_degree 6
--ipcp_off_acc 15 --ipcp_off_classes 16
--pref_num_mlc_prefetchers 1 --pref_mlc_prefetchers TYPE_SPP,DEST_MLC --spp_pf_thresh 50 --spp_fill_thresh 50
--tmp_l0_sets 4096
```

### 2.1 IPCP at the L1D (after Pakalapati & Panda, ISCA 2020)

**Training.** IPCP is trained on every L1D demand access (hit, miss, and first hit to a
prefetched line) at line granularity. It uses a direct-mapped 256-entry IP table with 10-bit
tags. Each entry holds:
- the IP's last line (low 24 bits);
- a 7-bit stride with a 2-bit confidence;
- a 9-bit signature of past strides;
- the stream bit and direction from the region table.

**Classes.** Each access is classified in priority order:

| class | trigger | prefetches (final degree) |
|---|---|---|
| GS (global stream) | the IP's current 2KB region is dense (≥24 of 32 lines touched, or a dense neighbour region continues into it) | next 16 lines in the stream direction |
| CS (constant stride) | stride confidence ≥ 2 | stride × 1..8 |
| CPLX (complex stride) | 512-entry signature-indexed stride table predicts with confidence ≥ 2 | walk up to 6 predicted strides |
| NL (next line) | L1D miss and no other class | line + 1 |

**Accuracy control.** A 1024-entry tracker remembers which class prefetched each line, and the
first demand use of that line counts as useful. Every 256 issues of a class, IPCP adjusts that
class's degree:
- accuracy below 20% scales the degree down, in quarter steps;
- accuracy above 50% scales it back up.

The NL class is also switched off entirely below 15% accuracy (`--ipcp_off_classes 16`). This
matters for mcf_r and xz_r, where NL was about 8–9% accurate. While a class is off, it keeps
"shadow-issuing" one candidate per trigger into the tracker without sending a request, and turns
back on at 30%.

**Duplicate filter.** A 256-entry recent-request filter drops duplicate requests. Its entries
carry a level bit, so an MLC-only far prefetch cannot suppress the later L1D prefetch of the same
line. That bug was found and fixed in sweep 3.

**Page crossing.** Prefetches may cross 4KB pages. An L1D prefetcher sits next to the DTLB, so
in hardware each cross-page prefetch needs a DTLB lookup; Scarab does not model that translation.

### 2.2 TMP at the L1D: PC-localized temporal prefetcher (in the spirit of Triage, MICRO 2019)

**Training.** TMP is trained on L1D demand misses and first hits to prefetched lines. It ignores
load PCs that IPCP already covers, meaning those with a confident stride or stream entry
(`pref_ipcp_pc_covered`). Its table therefore holds only irregular PCs, mostly pointer chasing.

**Recording.** A 256-entry training unit (16-bit PC tag plus the PC's last miss line) turns two
consecutive misses B then A of the same PC into a correlation B → A.

**Storage.** Correlations live in a 4096-set × 12-way table with SRRIP replacement. Each entry is
compact:
- a 10-bit partial tag of B;
- the successor A, stored as a 6-bit pointer into a 64-entry region table of upper address bits
  (64 MB regions) plus its low 20 line bits;
- 2-bit confidence with hysteresis, where 0 encodes an invalid way;
- 2-bit RRPV.

That is 40 bits per correlation. The compact format doubled capacity within the budget, and
capacity mattered in sweeps 2 and 3.

**Prefetching.** On a trigger access to A, TMP walks A → C → D up to degree 2 and fills the L1D.

**Why the L1D.** Training at the L1D and filling the L1D was the largest late gain (+1.8 points
on the dev set). Filling the same predictions into the MLC instead lost more than that (sweep 4,
`d_l0mlc`, −3.7 points). The profile explains why: many irregular loads miss only the 48KB L1D and
hit the 2MB MLC. For example, perlbench_r_2's top PC has 16.8K L1D misses and 1 MLC miss, and
omnetpp_r's top PCs have about 15K L1D misses and 5K MLC misses.

### 2.3 SPP at the MLC (after Kim et al., MICRO 2016)

SPP is trained on MLC demand accesses and stays within each 4KB page:
- **Signature table.** 256 pages, fully associative LRU. Each entry holds a 16-bit page tag, the
  last offset and a 12-bit delta signature.
- **Pattern table.** 512 entries. Each holds 4 deltas with 4-bit counters.
- **Lookahead.** Each prefetch's path confidence is the product of the delta probabilities,
  scaled by SPP's global accuracy. SPP keeps prefetching while that confidence is at least 50%,
  up to depth 16.
- **Cross-page history.** An 8-entry global history continues signatures into the next page.
- **Filter.** A 1024-entry filter dedups prefetches and measures accuracy.

Thresholds are 50/50, so every prefetch fills the MLC. The default 25/90 sent most prefetches to
the LLC and *lost* performance (sweep 1: SPP alone −0.8%). At 50/50, SPP adds about +0.8 points
on the dev set (`c_nospp` vs `c_best`), mostly on perlbench.

### 2.4 Storage budget (final configuration)

Every table in the simulator stores and compares exactly these widths. Partial tags alias as
they would in hardware, and prefetch targets are computed from the triggering access's address.
Scarab's existing prefetch request queues are part of the given interface and are not counted.

| structure | entries × bits | bytes |
|---|---|---|
| TMP correlation table | 4096 × 12 = 49,152 × 40 (tag 10, region ptr 6, low line 20, conf 2, rrpv 2) | 245,760 |
| TMP region table | 64 × 29 (valid 1, line addr >> 20: 22, lru 6) | 232 |
| TMP training unit | 256 × 59 (valid 1, PC tag 16, last line 42) | 1,888 |
| IPCP IP table | 256 × 55 (valid 1, tag 10, last line 24, stride 7, conf 2, sig 9, stream 1, dir 1) | 1,760 |
| IPCP complex-stride table | 512 × 9 (stride 7, conf 2) | 576 |
| IPCP region stream table | 16 × 84 (valid 1, region tag 30, bitmap 32, count 6, dir 5, last off 5, lru 4, dense 1) | 168 |
| IPCP recent-request filter | 256 × 18 (valid 1, tag 16, level 1) | 576 |
| IPCP accuracy tracker | 1024 × 18 (tag 14, class 3, shadow 1) | 2,304 |
| IPCP class counters | 4 × (2 × 16 + 3) | 18 |
| SPP signature table | 256 × 43 (valid 1, page tag 16, last off 6, sig 12, lru 8) | 1,376 |
| SPP pattern table | 512 × 48 (c_sig 4, 4 × (delta 7 + count 4)) | 3,072 |
| SPP prefetch filter | 1024 × 12 (tag 10, valid 1, useful 1) | 1,536 |
| SPP global history + accuracy | 8 × 33 + 20 | 36 |
| **total** | | **259,302 B = 253.2 KB** (limit 262,144 B) |

Earlier sweep binaries (`dirty_6`–`dirty_10`) compared full addresses in some small IPCP/SPP
fields that the budget counted as partial tags, which is a slight idealization:
- the IPCP recent-request filter, tracker and region table;
- the IPCP last line;
- the SPP signature-table and filter tags.

For the final run (`dirty_11`), those fields were cut to exactly the widths above, and the final
design was rerun on all 20 workloads. The full-width `dirty_10` build of the same design scored
+10.70%, against +10.71% for `dirty_11` (section 3.1). Every workload is within 0.3 points of its
`dirty_10` result, so the partial tags cost nothing measurable.

### 2.5 Implementability / rules

- **No oracle and no replay.** The prefetchers see only what the L1D/MLC hooks give them: PC,
  line address and hit/miss/prefetch-hit. TMP stores line *successions* in a bounded
  set-associative table with replacement, as Triage does. It never records or replays a trace.
- **Real requests.** Every prefetch goes through `pref_addto_dest_req_queue` → `new_mem_req` and
  takes full cache, MLC and memory latency. Nothing is placed into a cache directly.
- **Nothing else in Scarab changed.** The only edits to core files are the analysis-only profiler
  hooks:
  - `cmp_model.c`, `dcache_stage.c`, `memory/memory.c`, `node_stage.c`: one call each into
    `load_prof.cc`;
  - `op_info.h`: three bookkeeping flags.

  The profiler is off (`--load_prof_on 0`, the default) in every performance run, and it does not
  change timing when on. Other edits are confined to the prefetcher interface:
  `pref_table.def`, `pref_common.c` includes, `pref.param.def`, `pref.stat.def`, `param_files.def`.

## 3. Results

### 3.1 Final design, all 20 workloads (`lab4_final2`, `dirty_11`)

IPC speedup over golden_cove. The baseline is `lab4_final` `base`, the same golden_cove config.

| workload | golden_cove IPC | final design speedup |
|---|---|---|
| deepsjeng_r | 2.405 | +0.5% |
| exchange2_r | 3.641 | +0.0% |
| gcc_r | 1.673 | +2.5% |
| gcc_r_2 | 1.857 | +5.0% |
| gcc_r_3 | 0.998 | +90.3% |
| gcc_r_4 | 1.955 | +19.6% |
| gcc_r_5 | 1.967 | +15.4% |
| leela_r | 1.694 | +0.5% |
| mcf_r | 0.728 | +28.7% |
| omnetpp_r | 0.901 | +8.7% |
| perlbench_r | 2.752 | +5.7% |
| perlbench_r_2 | 3.384 | +3.9% |
| perlbench_r_3 | 2.061 | +14.3% |
| x264_r | 4.156 | +3.2% |
| x264_r_2 | 4.488 | +3.0% |
| x264_r_3 | 4.389 | +3.4% |
| xalancbmk_r | 1.035 | +25.9% |
| xz_r | 0.786 | +2.5% |
| xz_r_2 | 2.339 | +3.8% |
| xz_r_3 | 1.617 | +3.4% |
| **geomean (20)** | | **+10.71%** |

Per-workload IPC of the final design: `results/final2_visualize.txt` (sci's IPC table).
Per-level IPC, misses (MPKI), coverage, accuracy and timeliness for the DCACHE and MLC: `results/level_metrics.md` (from sci's counter tables via `tools/level_metrics.py`).
Baseline: `results/final_visualize.txt`. Geomean table: `results/final2_geomean.md`.

### 3.2 Where the gain comes from

The ranking follows the load analysis:

**Largest gains.** These are the workloads whose misses are stride/stream PCs (IPCP), plus
indirect and pointer misses that recur (TMP):
- gcc_r_3: +90%. Its +40 B stride PCs miss heavily; MLC misses −92%.
- mcf_r: +29%. +72 B / −216 B strides, plus the indirect arc→node loads; MLC misses −83%.
- xalancbmk_r: +26%.
- gcc_r_4 / gcc_r_5: +15–20%. These contain next_line and stride sweeps.
- perlbench_r_3: +14%.

**Pointer-dominated workloads gain less.** These include omnetpp_r (+9%), xz_r (+2–4%) and
perlbench_r (+4–6%). Their "unknown" misses recur only partially within a 10M-instruction
simpoint. TMP covers what repeats, but compulsory pointer misses cannot be predicted without an
oracle.

**Low-miss workloads stay flat.** exchange2_r (no misses), deepsjeng_r and leela_r gain
0–0.5%, and none regresses. The accuracy throttles keep useless prefetches from costing
bandwidth.

**Miss reductions.** These come from sci's DCACHE_MISS / MLC_MISS tables for the same design in
`lab4_final` (`f_l0only`, `results/final_visualize.txt`). L1D load misses fall by 44.5% on average
and MLC misses by 60.0%. Examples:
- gcc_r: L1D misses −65%;
- mcf_r: −40% L1D, −83% MLC;
- x264_r_2: MLC misses −81%.

deepsjeng_r's L1D misses rise 7.7%, because prefetches evict a little useful data. Its IPC is
still +0.5%.

### 3.3 Design exploration (6-workload dev set, geomean IPC vs golden_cove)

The dev set is mcf_r, omnetpp_r, xalancbmk_r, xz_r, gcc_r_3 and perlbench_r_3. These are the
backend-bound workloads with the most headroom: a perfect-dcache speedup of at least 70%.

| sweep (binary) | config | geomean | lesson |
|---|---|---|---|
| s1 (`dirty_6`) | IPCP alone | +17.20% | L1D per-PC stride/stream is the main win |
| | SPP alone (25/90 thresholds) | −0.82% | low thresholds sent mostly LLC (far) prefetches |
| | TMP alone (MLC) | +0.47% | |
| | IPCP + SPP | +15.69% | |
| | IPCP + SPP + TMP | +18.03% | |
| s2 (`dirty_7`) | IPCP + TMP (`it`) | +19.57% | |
| | + gate all classes <15% (`it_off15`) | +19.56% | |
| | + 4 far MLC prefetches (`it_mlc4`) | +16.89% | far prefetches suppressed L1D ones (filter bug, fixed in s3) |
| | + higher IPCP degrees 10/6/4 (`it_agg`) | +20.21% | |
| | + TMP degree 4 (`it_d4`) | +19.69% | |
| | 4× TMP table, **over budget** probe (`it_big`) | +20.94% | TMP is capacity-limited, which motivated the compact entry format |
| | + SPP at 50/50 (`its50`) | +20.19% | |
| s3 (`dirty_9`) | IPCP 10/6/4 + NL-only gate 15% + SPP 50/50 + compact 240KB TMP at MLC (`c_best`) | +22.92% | |
| | without SPP (`c_nospp`) | +22.14% | SPP worth +0.8 points |
| | + 4 far MLC prefetches (`c_mlc4`) | +21.79% | far prefetches still don't pay |
| | TMP split: 2048 L1D-trained + 2048 MLC sets (`c_l0`) | +24.74% | L1D-trained TMP, skipping IPCP-covered PCs: +1.8 points |
| | NL gate at 25% (`c_nlg25`) | +21.75% | |
| | IPCP degrees 16/8/6 (`c_agg2`) | +23.70% | |
| | TMP 2048 sets (`c_t2k`) | +21.92% | halving TMP costs 1 point |
| s4 (`dirty_10`) | `c_l0` + degrees 16/8/6 (`d_base`, 2k/2k) | +25.48% | |
| | L1D TMP min conf 2 (`d_l0c2`) | +24.28% | |
| | L1D TMP degree 1 (`d_l0d1`) / 4 (`d_l0d4`) | +24.87% / +25.53% | |
| | 3072 L1D + 1024 MLC sets (`d_3k1k`) | +25.56% | |
| | **all 4096 sets L1D-trained, no MLC TMP (`d_l0only`)** | **+25.60%** | chosen: best, and smaller (one training unit) |
| | L1D-trained TMP filling the MLC (`d_l0mlc`) | +21.74% | must fill the L1D |

**Full suite, `lab4_final` (`dirty_10`, all 20 workloads).** The two finalists:
- `f_3k1k`: +10.66%;
- `f_l0only`: +10.70%. Neither regresses on any workload (`results/final_geomean.md`).

`f_l0only` became the final design, rerun as `dirty_11` with exact tag widths (section 3.1).

### 3.4 Reproducing

```
cd /path/to/CSE220-project/scarab-infra
./sci --sim lab4_final2        # or analysis/tools/run_batches.sh: 5 sequential batches of ~12 sims
./sci --visualize lab4_final2 > /path/to/CSE220-project/round1-lab4/results/final2_visualize.txt
cd /path/to/CSE220-project/round1-lab4
python3 -I tools/geomean.py base results/final_visualize.txt < results/final2_visualize.txt
```

After a batched run, `./sci --status lab4_final2` undercounts: it shows only the last batch's
12 sims as completed. It counts sims from `logs/job_N.out`, and each batch reuses those names
from `job_0`. All 59 sims' results are present, and all 20 workloads appear in sci's IPC table.
