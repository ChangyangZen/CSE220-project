# Scarab source patches, one per simulator build

Each patch is the full source change (modified files plus new files) against Scarab commit
`63fc7eb` ("prefetcher: update throttle feedback for all prefetch destinations (#668)").
sci names an uncommitted build `scarab_63fc7eb-dirty_N`; the patch with the same name is the exact
source of that binary, saved when it was built.

| Build | Used by (sci experiment) | Experiments |
|---|---|---|
| dirty_3 | `lab4_prof`, `lab4_prof2` | 0 · load-PC profile of the Golden Cove baseline |
| dirty_6 | `lab4_s1` | 1–4 · sweep 1: IPCP, SPP, TMP alone and combined |
| dirty_7 | `lab4_s2` | 5–9 · sweep 2: IPCP + TMP tuning, TMP capacity probe, SPP 50/50 |
| dirty_8 | – | built, but no saved descriptor uses it |
| dirty_9 | `lab4_s3` | 10–12 · sweep 3: combined design, compact TMP, TMP trained at L1D |
| dirty_10 | `lab4_s4`, `lab4_final` | 13–14 · sweep 4; full-suite finalists |
| dirty_11 | `lab4_final2` | 15 · **original design**, exact partial-tag widths, all 20 inputs |
| dirty_13 | `lab4opt_a`, `_b`, `_c`, `_d`, `_full` | 16–21 · round 2 (lab4-opt) and the **final design** |

dirty_13 adds every round-2 change as a runtime flag whose default reproduces dirty_11, so one
binary covers the control and all round-2 variants. `scarab_63fc7eb-dirty_13.sha256` is that
binary's hash.

The repo's `scarab/` directory is Scarab `63fc7eb` with the dirty_13 patch already applied. To
rebuild any other build, apply its patch to a clean `63fc7eb` checkout:

```
git clone https://github.com/litz-lab/scarab.git && cd scarab
git checkout 63fc7eb
git apply /path/to/CSE220-project/patches/scarab/scarab_63fc7eb-dirty_9.patch   # for example
```
