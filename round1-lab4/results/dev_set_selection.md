# Dev-set selection: perfect-L1D headroom

Source: the `lab2` sci experiment (`experiments/lab2.json`), config `PDC` = `--perfect_dcache 1`
(every load hits the L1D), against that experiment's `baseline` config. Values are from
`./sci --visualize lab2` (SimPoint-weighted IPC). The lab2 baseline is Scarab's default config,
not exactly the Lab 4 Golden Cove config, so these numbers rank the inputs rather than give exact
Lab 4 ceilings.

Rule: inputs with a perfect-L1D speedup of at least 70% form the 6-input dev set.

| Input | Baseline IPC | Perfect-L1D IPC | Speedup | Dev set |
|---|---:|---:|---:|:---:|
| xalancbmk_r | 1.1193 | 3.2975 | +194.62% | ✔ |
| xz_r | 0.8511 | 2.2905 | +169.12% | ✔ |
| omnetpp_r | 0.9896 | 2.6417 | +166.94% | ✔ |
| mcf_r | 0.7600 | 1.6696 | +119.68% | ✔ |
| gcc_r_3 | 1.1899 | 2.3223 | +95.16% | ✔ |
| perlbench_r_3 | 2.2317 | 3.8354 | +71.86% | ✔ |
| xz_r_3 | 1.6822 | 2.6085 | +55.07% | |
| gcc_r_4 | 2.0772 | 2.9532 | +42.17% | |
| xz_r_2 | 2.3780 | 3.2424 | +36.35% | |
| perlbench_r | 2.8537 | 3.7145 | +30.17% | |
| gcc_r_5 | 2.0683 | 2.4396 | +17.95% | |
| gcc_r | 1.6688 | 1.8831 | +12.84% | |
| gcc_r_2 | 1.8780 | 2.1107 | +12.39% | |
| perlbench_r_2 | 3.2799 | 3.6184 | +10.32% | |
| x264_r | 4.1864 | 4.5669 | +9.09% | |
| deepsjeng_r | 2.4289 | 2.6410 | +8.73% | |
| x264_r_3 | 4.4171 | 4.7305 | +7.09% | |
| x264_r_2 | 4.5132 | 4.7999 | +6.35% | |
| leela_r | 1.6877 | 1.7230 | +2.10% | |
| exchange2_r | 3.6412 | 3.6485 | +0.20% | |
