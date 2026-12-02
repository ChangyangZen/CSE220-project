# Final design (lab4opt_c:skip2c params) on all 20 inputs, 2026-11-29

- 6 dev inputs from lab4opt_c:skip2c; 14 others from lab4opt_full:final (identical params, binary dirty_13).
- vs Golden Cove (lab4_final:base): 1.10778x (+10.778%); earlier design dirty_11 (lab4_final2:final): 1.10706x.
- vs dirty_11: +0.065% geomean; 14 wins, 1 tie (exchange2_r), 5 losses (x264_r x3, perlbench_r, xalancbmk_r), worst -0.07%.
- Per-level tables: results/level_metrics_lab4opt_final.md (tools/level_metrics.py, now accepts several final files).
- Run note: cancelling a sweep mid-batch leaves scarab-infra/*_tmp_run.sh files; sci then skips those sims
  as "another script will run it". Delete that experiment's tmp_run.sh files before rerunning.
