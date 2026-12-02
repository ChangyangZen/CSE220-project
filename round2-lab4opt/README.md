# Round 2 (lab4-opt): changes to the original design

Round 2 starts from the original design's exact source (build dirty_11,
`../patches/scarab/scarab_63fc7eb-dirty_11.patch`). Every round-2 change is a runtime parameter whose
default reproduces dirty_11, so one binary, build dirty_13 (the repo's `../scarab/` tree), covers the
control and every variant.

## Steps

| Step | Implementation | Checks without simulation | Simulation |
|---|---|---|---|
| 1 · correctness fixes | `--ipcp_fix_rr`, `--spp_fix_filter`, `--ipcp_fix_dir`, `--tmp_fix_rt`; counters for attempts, queue matches, rejections, filter hits, every suppression case, stale TMP issues and skipped training | unit tests (original and fixed mode each) | `lab4opt_a`: control +0.03% vs original; bugs fire < 1 per 1,000 instructions |
| 2 · prefetch distance | `--ipcp_gs_lead`, `--ipcp_cs_lead`; online controller `--ipcp_lead_ctrl` (lead states 0/2/4, 256-attempt windows, thresholds `--ipcp_lead_*`), unit-tested but not simulated | unit tests: signed strides, reversal, page boundary, startup, stream up/down, controller | `lab4opt_b`: stream lead 2 +0.10%; the best lead differs by workload (mcf_r wants 4, gcc_r_3 wants 0 for strides) |
| 3 · TMP changes | `--tmp_pc_ctx`, `--tmp_l0_deep_conf`, `--tmp_skip_mode 0/1/2`, `--ipcp_clear_stream_jump`, `--tmp_promote_depth` | unit tests | `lab4opt_c`: skip mode 2 + stream-bit clearing +0.14%; PC context, confidence 2 and skip mode 0 lose |
| 4 · parameter sweep | existing parameters plus `--ipcp_ip_table_bits 9` and `--pref_num_mlc_prefetchers 0` | storage check | `lab4opt_d`: stopped before completion, no results |
| final | control + `--ipcp_clear_stream_jump 1 --tmp_skip_mode 2` | storage check | `lab4opt_full` (14 inputs) + `lab4opt_c` (6 dev inputs): 1.10778× vs 1.10706× for dirty_11 ([results/lab4opt_full_summary.md](results/lab4opt_full_summary.md)) |

Storage is computed by `tools/budget.py` and enforced by `tools/make_sweep.py`, which refuses to
write any descriptor over 262,144 B; see [BUDGET.md](BUDGET.md).

Binary: `scarab_63fc7eb-dirty_13`. Its source is `../patches/scarab/scarab_63fc7eb-dirty_13.patch`
and its hash is in the matching `.sha256`.

## Checks that need no simulator

- `tests/run_tests.sh` runs 27 deterministic cases.
  - The three prefetcher sources (from `../scarab/src`) are compiled into the test against a fake
    queue that can accept, match or reject.
  - Each case runs in its own process.
  - Each step-1 case runs twice. In original mode the bug must reproduce. In fixed mode it must
    not, and real duplicates must still be filtered.
- `tests/run_equiv.sh` replays 2M synthetic accesses through the dirty_11 sources and the round-2
  sources, then hashes every queue request. Set `OLD_SRC` to the `src/` of a tree with the dirty_11
  patch applied.
  - The stream mixes streams, strides, pointer chains over more than 64 regions, and noise, with a
    queue that fills.
  - With defaults the hashes are identical: 2,670,592 requests.
  - `LAB4_PARAMS=IPCP_FIX_RR=1` and `TMP_FIX_RT=1` change the hash, as expected.

## Running

```
tools/make_sweep.py sweeps/lab4opt_X.json   # writes <scarab-infra>/json/lab4opt_X{,_bNN}.json
tools/run_sweep.sh lab4opt_X                # batches of <= 12 sims, then sci --visualize
tools/run_all.sh                            # a, b, c, d in order (442 sims, about 4 h)
tools/compare.py --base lab4opt_a:ctl --traffic --diag lab4opt_a lab4opt_b ...
```

- Environment: `INFRA_DIR` and `SCARAB_DIR` default to the repo's `scarab-infra/` and `scarab/`.
  Set `SCI_ROOT_DIR` and `SCI_TRACES_DIR` for `make_sweep.py`, and `SIM_ROOT` for `compare.py`
  (default `~/simulations`).
- `run_sweep.sh` sets `DOCKER_CONFIG` to `dockercfg/`, an empty config, so sci pulls the public
  simulation image anonymously, and `SCI_BUILDS_MAX_AGE_DAYS=0`, so cached binaries are never pruned.
- `compare.py` divides sci's own full-precision per-workload values (from each experiment's
  aggregate file under the sim root). It always also reports against Golden Cove
  (`lab4_final:base`) and dirty_11 (`lab4_final2:final`). Run over those two experiments, it
  reproduces the original design's +10.71% (1.10706×).
