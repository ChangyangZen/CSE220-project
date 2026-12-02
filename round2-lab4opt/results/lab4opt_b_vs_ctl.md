### IPC vs ctl (paired, unrounded sci aggregates)

| workload | ctl IPC | lab4opt_b:cs2 | lab4opt_b:gs2 | lab4opt_b:l2 | lab4opt_b:l4 |
|---|---:|---:|---:|---:|---:|
| gcc_r_3 | 1.8981 | -1.02% | +0.32% | -0.72% | -2.21% |
| mcf_r | 0.9372 | +0.62% | +0.48% | +0.98% | +1.87% |
| omnetpp_r | 0.9800 | +0.01% | +0.00% | +0.06% | +0.01% |
| perlbench_r_3 | 2.3554 | -0.01% | +0.00% | -0.03% | -0.02% |
| xalancbmk_r | 1.3049 | +0.09% | -0.07% | -0.22% | -0.08% |
| xz_r | 0.8069 | -0.06% | -0.12% | -0.07% | -0.14% |
| **geomean (6)** | | **-0.06%** | **+0.10%** | **+0.00%** | **-0.10%** |
| largest regression | | -1.02% gcc_r_3 | -0.12% xz_r | -0.72% gcc_r_3 | -2.21% gcc_r_3 |

| geomean | ctl | lab4opt_b:cs2 | lab4opt_b:gs2 | lab4opt_b:l2 | lab4opt_b:l4 |
|---|---:|---:|---:|---:|---:|
| vs Golden Cove (6) | +25.67% | +25.59% | +25.80% | +25.67% | +25.54% |
| vs dirty_11 (6) | +0.03% | -0.03% | +0.14% | +0.03% | -0.07% |

### Misses, traffic, timeliness (per 1000 instructions, mean over the 6 workloads)

| counter | ctl | lab4opt_b:cs2 | lab4opt_b:gs2 | lab4opt_b:l2 | lab4opt_b:l4 |
|---|---:|---:|---:|---:|---:|
| DCACHE_MISS | 34.973 | 34.593 | 34.730 | 34.534 | 33.574 |
| MLC_MISS | 4.530 | 4.488 | 4.554 | 4.516 | 4.486 |
| L1_MISS | 3.935 | 3.914 | 3.888 | 3.868 | 3.800 |
| PREF_DCACHE_TOTAL_USED | 8.779 | 8.819 | 8.865 | 8.903 | 8.975 |
| DCACHE_PREF_LATE | 4.395 | 4.326 | 4.248 | 4.185 | 4.059 |
| MLC_PREF_UNIQUE_HIT | 0.101 | 0.101 | 0.102 | 0.101 | 0.105 |
| MLC_PREF_LATE | 0.069 | 0.064 | 0.070 | 0.066 | 0.061 |
| PREF_DL0REQ_QUEUE_SENTREQ | 30.367 | 30.360 | 30.275 | 30.322 | 30.342 |
| PREF_UMLC_REQ_QUEUE_SENTREQ | 0.501 | 0.473 | 0.494 | 0.469 | 0.467 |
| PREF_UL1REQ_QUEUE_SENTREQ | 3.633 | 3.517 | 3.397 | 3.253 | 2.811 |
| PREF_DL0REQ_QUEUE_FULL | 0.175 | 0.227 | 0.241 | 0.285 | 0.344 |
| PREF_UMLC_REQ_QUEUE_FULL | 0.000 | 0.000 | 0.001 | 0.000 | 0.000 |
| PREF_DL0REQ_SEND_QUEUE_STALL | 18.323 | 18.895 | 20.470 | 20.799 | 22.496 |
| PREF_UMLC_REQ_SEND_QUEUE_STALL | 0.279 | 0.273 | 0.371 | 0.274 | 0.357 |

### Predictor diagnostics (per 1000 instructions, mean over the 6 workloads)

| counter | ctl | lab4opt_b:cs2 | lab4opt_b:gs2 | lab4opt_b:l2 | lab4opt_b:l4 |
|---|---:|---:|---:|---:|---:|
| IPCP_ATTEMPT | 21.542 | 21.566 | 21.508 | 21.609 | 21.641 |
| IPCP_Q_MATCH | 1.063 | 1.054 | 1.051 | 1.044 | 1.015 |
| IPCP_Q_REJECT | 0.134 | 0.180 | 0.185 | 0.224 | 0.267 |
| IPCP_RR_FILTER | 322.207 | 321.140 | 322.243 | 319.312 | 315.247 |
| IPCP_RR_SUPPRESS_REJ | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| IPCP_RR_SUPPRESS_SHADOW | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| IPCP_SHADOW_ISSUE | 3.866 | 3.897 | 3.956 | 3.955 | 4.017 |
| IPCP_SHADOW_DUP | 0.567 | 0.577 | 0.575 | 0.567 | 0.608 |
| IPCP_DIR_VICTIM | 0.001 | 0.001 | 0.001 | 0.001 | 0.001 |
| IPCP_ISSUE_GS | 6.458 | 6.409 | 6.538 | 6.504 | 6.545 |
| IPCP_ISSUE_CS | 2.919 | 3.026 | 2.827 | 2.883 | 2.827 |
| IPCP_USEFUL_GS | 3.479 | 3.456 | 3.523 | 3.501 | 3.544 |
| IPCP_USEFUL_CS | 1.410 | 1.431 | 1.332 | 1.331 | 1.270 |
| IPCP_LATE_GS | 1.154 | 1.159 | 1.042 | 1.049 | 1.013 |
| IPCP_LATE_CS | 0.536 | 0.455 | 0.498 | 0.419 | 0.345 |
| IPCP_LEAD_UP | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| IPCP_LEAD_DOWN | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| SPP_ATTEMPT | 0.551 | 0.525 | 0.544 | 0.518 | 0.522 |
| SPP_Q_MATCH | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| SPP_Q_REJECT | 0.000 | 0.000 | 0.001 | 0.000 | 0.000 |
| SPP_FILTER_HIT | 0.164 | 0.161 | 0.160 | 0.155 | 0.175 |
| SPP_FILTER_STALE | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| SPP_REJECT_CREDIT | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_L0_ISSUE | 30.440 | 30.438 | 30.407 | 30.437 | 30.469 |
| TMP_ATTEMPT | 30.480 | 30.485 | 30.463 | 30.498 | 30.546 |
| TMP_Q_MATCH | 7.833 | 7.867 | 7.885 | 7.939 | 8.023 |
| TMP_Q_REJECT | 0.041 | 0.047 | 0.057 | 0.061 | 0.077 |
| TMP_ISSUE_D1 | 15.702 | 15.703 | 15.697 | 15.707 | 15.727 |
| TMP_ISSUE_D2 | 14.737 | 14.736 | 14.710 | 14.730 | 14.742 |
| TMP_ISSUE_D3 | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_ISSUE_D4 | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_META_INSERT | 4.463 | 4.452 | 4.447 | 4.443 | 4.420 |
| TMP_RT_REPLACE | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_RT_STALE | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_RT_STALE_REFS | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_STALE_ISSUE | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_TRAIN_SKIP | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 |
| TMP_SKIP_TRIG | 10.388 | 10.375 | 10.100 | 10.069 | 10.055 |
