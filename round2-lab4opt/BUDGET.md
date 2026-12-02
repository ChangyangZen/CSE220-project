# Round 2 storage ledger

`tools/budget.py` computes this ledger from a configuration's Scarab parameters. `tools/make_sweep.py`
runs it on every configuration and refuses to write any descriptor that exceeds 262,144 B. Fields
are charged at the packed widths that the simulator stores and compares.

## Incumbent (dirty_11) and lab4-opt additions

| structure | entries × bits | bytes | charged when |
|---|---:|---:|---|
| IPCP IP table | 256 × 55 (valid 1, tag 10, last line 24, stride 7, conf 2, sig 9, stream 1, dir 1) | 1,760 | always (512 × 55 = 3,520 with `--ipcp_ip_table_bits 9`) |
| IPCP complex-stride table | 512 × 9 | 576 | always |
| IPCP region stream table | 16 × 84 | 168 | always |
| IPCP recent-request filter | 256 × 18 (valid 1, tag 16, level 1) | 576 | always |
| IPCP accuracy tracker | 1,024 × 18 (tag 14, class 3, shadow 1) | 2,304 | always |
| IPCP class counters | 4 × 35 | 18 | always |
| TMP correlation table | 49,152 × 40 (tag 10, region ptr 6, low line 20, conf 2, rrpv 2) | 245,760 | always (sets × ways) |
| TMP region table | 64 × 29 (valid 1, upper line bits 22, lru 6) | 232 | always |
| TMP training unit | 256 × 59 | 1,888 | always |
| SPP signature table | 256 × 43 | 1,376 | SPP enabled |
| SPP pattern table | 512 × 48 | 3,072 | SPP enabled |
| SPP prefetch filter | 1,024 × 12 | 1,536 | SPP enabled |
| SPP global history + accuracy | 8 × 33 + 20 | 36 | SPP enabled |
| **incumbent total** | | **259,302** | margin 2,842 B |
| + TMP region reference counts | 64 × 16 | 128 | `--tmp_fix_rt 1` |
| + IPCP lead controller | 2 × (attempts 9, rejects 9, timely 9, late 9, state 2) | 10 | `--ipcp_lead_ctrl 1` |
| + IPCP→TMP trigger-coverage bit | 1 bit, charged as 1 B | 1 | `--tmp_skip_mode 2` |
| **all additions** | | **259,441** | margin 2,703 B |

These changes add no state:
- `--ipcp_fix_rr`, `--ipcp_fix_dir` and `--spp_fix_filter` only reorder existing reads and writes.
- `--ipcp_clear_stream_jump` clears an existing bit.
- `--ipcp_gs_lead` and `--ipcp_cs_lead` are fixed adder constants.
- `--tmp_pc_ctx` XORs hashed PC bits into the existing set index and partial tag.
- `--tmp_l0_deep_conf` changes a compare threshold.
- `--tmp_promote_depth` gates an existing RRPV write.

## Evaluation-only state (not charged; no predictor decision reads it)

- All `IPCP_*`, `SPP_*` and `TMP_*` statistics, including `IPCP_LEAD_*_SUM`.
- `Ipcp.rr_why`: why each recent-request entry was installed. It is used to count incumbent suppressions.
- `Spp_Filter.diag_rejected`: the filter entry came from a rejected request.
- `Tmp.diag_tgt`: each way's true successor, used to count stale issues.
- With `--tmp_fix_rt 0`, the reference counts are diagnostics only. The incumbent's region allocation ignores them.
- `pref_last_queue_result()` in `pref_common.c` tells a fresh queue insertion from a match. Only statistics read it. Predictor commit decisions use the queue API's existing accept/reject return value.

## How bounded hardware realizes the simulator's encodings

- **LRU timestamps.** IPCP's region table (16 entries), SPP's signature table (256) and TMP's region
  table (64) store a 64-bit `Counter` timestamp per entry in the simulator. Hardware keeps a
  log2(N)-bit recency rank per entry: 4, 8 and 6 bits, which is what the ledger charges.
  - On a touch, every entry ranked more recent than the touched one ages by one, and the touched
    entry becomes rank 0.
  - The victim is the entry at rank N−1, or an invalid entry.
  - This ordering is identical to comparing timestamps, so the simulated victim choice is exact.
- **TMP's free-slot choice** (`--tmp_fix_rt`): "LRU among slots with zero references (or the
  outgoing slot at one reference)".
  - The hardware masks the 6-bit ranks with a 64-wide zero-detect over the counts, then takes the
    oldest of the eligible slots.
  - Training is off the demand path. Each update performs at most one count decrement and one
    increment.
  - The maximum count is 49,152 correlations, so 16 bits suffice.
- **Validity encodings.**
  - TMP: conf 0 marks an invalid way.
  - IPCP tracker: class 0 marks an empty entry.
  - CSPT: conf 0 means no prediction.
  - SPP pattern table: a zero count means an unused delta.
  - IPCP's IP table, RR filter and region table, and SPP's signature table and filter, carry an
    explicit valid bit.
- **Controller counters** saturate at 9 bits (511). `ipcp_lead_win` must be ≤ 511, and an
  `ASSERTM` checks this.
- **Lookup and issue delay.** A lead changes only the target addresses, not the number of
  candidates or table reads per trigger. PC context adds an XOR before the TMP index and tag
  compare.
- **Trigger-coverage bit.** Scarab invokes IPCP's DCACHE callback before TMP's (by `pref_table`
  order), so mode 2 reads a bit IPCP computed for the same access. In hardware this is a wire
  between the two predictors in the same cycle.
