# CSE220 Lab 4: L1D and L2 data prefetcher for Golden Cove

A hardware data prefetcher for the Golden Cove core model in [Scarab](https://github.com/litz-lab/scarab),
built within a 256 KB (262,144 B) metadata budget and evaluated on 20 SPEC CPU2017 `rate_int`
inputs (top-3 SimPoints each, 59 SimPoints). The final design combines three prefetchers:

- **IPCP**, Instruction Pointer Classifier-based spatial Prefetching (Pakalapati & Panda, ISCA 2020), at the L1D
- **TMP**, our PC-localized temporal prefetcher (in the spirit of Triage, Wu et al., MICRO 2019), trained and filled at the L1D
- **SPP**, Signature Path Prefetcher (Kim et al., MICRO 2016), at the L2

## Results

IPC geomean vs the Golden Cove baseline (no L1D or L2 prefetcher):

| Design | Storage | 20 inputs | 6-input dev set |
|---|---:|---:|---:|
| Golden Cove baseline | – | 1.00000× | +0.00% |
| Original design (round 1, build dirty_11) | 259,302 B | **1.10706×** | +25.63% |
| Final design (round 2, build dirty_13) | 259,431 B | **1.10778×** | +25.84% |

Ideas were screened on a 6-input dev set (mcf_r, omnetpp_r, xalancbmk_r, xz_r, gcc_r_3,
perlbench_r_3): the inputs that gain at least 70% from a perfect L1D
([round1-lab4/results/dev_set_selection.md](round1-lab4/results/dev_set_selection.md)).
Dev-set speedups run about 2.4× the full-suite figure.

## Layout

```
.
├── scarab/                 Scarab at commit 63fc7eb with the final design applied (build dirty_13)
│   └── src/prefetcher/     Our prefetchers: pref_ipcp.*, pref_tmp.*, pref_spp.*, load_prof.*, pref_lab4.param.*
├── scarab-infra/           scarab-infra at commit 58f2076 with our sci changes applied
├── patches/
│   ├── scarab/             Exact source of every simulator build used, as patches on Scarab 63fc7eb
│   └── scarab-infra.patch  Our sci changes (derived/ratio stats in --visualize)
|── experiments/            sci experiment files (one JSON per experiment): round1/, round2/ (batches/ = split runs), lab2.json
    ├── round1-lab4/            Round 1: profile, sweeps 1–4, original design on the full suite
    │   ├── REPORT.md           Design and results write-up
    │   ├── tools/              Analysis scripts (geomean, level metrics, load-profile analysis, batching)
    │   ├── results/            sci --visualize output and derived tables per sweep
    │   ├── profiles/           Load-PC profiles of the baseline (per SimPoint CSVs)
    │   └── logs/               Build and simulation logs
    └── round2-lab4opt/         Round 2: correctness fixes, prefetch distance, TMP changes, final design
        ├── README.md           Steps, checks and how the sweeps were run
        ├── BUDGET.md           Storage accounting
        ├── sweeps/             Sweep definitions (expanded into sci descriptors by tools/make_sweep.py)
        ├── tools/              Sweep generation, running, comparison, budget and level-metric scripts
        ├── tests/              Simulator-free unit and equivalence tests for the prefetcher sources
        ├── results/            Per-sweep results and the full-suite summary
        └── logs/
```

### Upstream sources

| Directory | Upstream | Commit | Our changes |
|---|---|---|---|
| `scarab/` | https://github.com/litz-lab/scarab | `63fc7eb` (prefetcher: update throttle feedback for all prefetch destinations, #668) | `patches/scarab/scarab_63fc7eb-dirty_13.patch` |
| `scarab-infra/` | https://github.com/litz-lab/scarab-infra | `58f2076` (Update SPEC 2026 memory usage, #462) | `patches/scarab-infra.patch` |

Scarab's git submodules are not copied. Before building, fetch them into `scarab/src/deps/` at these
commits:

| Submodule | URL | Commit |
|---|---|---|
| `src/deps/dynamorio` | https://github.com/DynamoRIO/dynamorio.git | `81ac8e5c065fd478e662c2f6f5c5de8c5d4ff601` |
| `src/deps/mbuild` | https://github.com/intelxed/mbuild.git | `09b6654be0c52bf1df44e88c88b411a67b624cbd` |
| `src/deps/xed` | https://github.com/intelxed/xed.git | `d57a3bd0a8ad7a1f0c6e2a1b58060d9014021098` |

## Experiments

| # | Experiment | Build | sci experiment | Results |
|---|---|---|---|---|
| 0 | Load-PC profile of the baseline | dirty_3 | `lab4_prof`, `lab4_prof2` | `round1-lab4/results/top10_load_pcs.*`, `round1-lab4/profiles/` |
| 1–4 | Sweep 1: IPCP, SPP, TMP alone and combined | dirty_6 | `lab4_s1` | `round1-lab4/results/s1_*` |
| 5–9 | Sweep 2: IPCP + TMP tuning, TMP capacity probe, SPP 50/50 | dirty_7 | `lab4_s2` | `round1-lab4/results/s2_*` |
| 10–12 | Sweep 3: combined design, compact TMP, TMP at L1D | dirty_9 | `lab4_s3` | `round1-lab4/results/s3_*` |
| 13–14 | Sweep 4: L1D TMP tuning and placement | dirty_10 | `lab4_s4` | `round1-lab4/results/s4_*` |
| 15 | Full suite: finalists, then the original design with exact tag widths | dirty_10, dirty_11 | `lab4_final`, `lab4_final2` | `round1-lab4/results/final*` |
| 16 | Round 2 step 1: four correctness fixes (the control) | dirty_13 | `lab4opt_a` | `round2-lab4opt/results/lab4opt_a_*` |
| 17 | Round 2 step 2: prefetch distance (lead) | dirty_13 | `lab4opt_b` | `round2-lab4opt/results/lab4opt_b_*` |
| 18–21 | Round 2 step 3: TMP PC context, confidence, replacement, IPCP→TMP coordination | dirty_13 | `lab4opt_c` | `round2-lab4opt/results/lab4opt_c_*` |
| – | Round 2 step 4: parameter sweep (stopped before completion, no results) | dirty_13 | `lab4opt_d` | – |
| final | Final design on the 14 remaining inputs (6 dev inputs reused from step 3) | dirty_13 | `lab4opt_full` | `round2-lab4opt/results/lab4opt_full_summary.md`, `level_metrics_lab4opt_final.md` |

## Reproducing

1. Fetch Scarab's submodules into `scarab/src/deps/` (table above).
2. Edit the paths in `experiments/` for your machine: `root_dir` and `traces_dir` are set to
   `/path/to/sci-root` placeholders, and `scarab_path` to `/path/to/CSE220-project/scarab`.
3. Copy the files from `experiments/` into `scarab-infra/json/`, build with
   `./sci --build-scarab <build descriptor>`, then run `./sci --sim <experiment>` and
   `./sci --visualize <experiment>`.
4. Geomeans and level metrics come from the scripts in each round's `tools/`, applied to the
   `--visualize` output (for example `round1-lab4/tools/geomean.py`, `round2-lab4opt/tools/level_metrics.py`).

Notes:
- `scarab/` builds the final design. To rebuild an earlier build, start from a clean Scarab `63fc7eb`
  and apply that build's patch from `patches/scarab/` (see its README).
- Logs and result files show the original machine's paths replaced by the same placeholders.
- Simulator binaries are not included; rebuild them from the sources.
- SPEC CPU2017 traces are not included (licensed).
- Round-2 changes are runtime flags whose defaults reproduce the original design. The final design
  turns on the four fixes (`--ipcp_fix_rr 1 --spp_fix_filter 1 --ipcp_fix_dir 1 --tmp_fix_rt 1`)
  and the coordination change (`--ipcp_clear_stream_jump 1 --tmp_skip_mode 2`); the full command
  line is in `round2-lab4opt/sweeps/lab4opt_full.json`.
- The round-2 unit tests run without a simulator: `round2-lab4opt/tests/run_tests.sh` (27 cases).
