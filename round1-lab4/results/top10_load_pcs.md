# Top-10 load PCs per workload (baseline golden_cove)

Counts are SimPoint-weighted averages over the workload's top-3 simpoints (each a 10M-instruction region after 50M warmup). `uniq addr` is the number of distinct byte addresses the PC touched in one simpoint (weighted mean). Pattern rules: >50% of consecutive same-PC deltas must follow the pattern.

Columns: `accesses` = retired executions of the load; `DC misses` = executions that missed the L1D (including those that merged into an outstanding miss); `MLC misses` = demand MLC-miss requests the PC created (a demand that merges into an in-flight prefetch is not counted); `LLC misses` = executions whose data came from DRAM; `uniq lines` = distinct 64B lines touched. `excl. repeats` re-classifies with zero deltas (repeated same-address accesses) removed; `top delta` is the most common byte delta and its share, plus the share of zero deltas when above 5%.


## deepsjeng_r  (simpoints: 3284, 41830, 50298)


**Top-10 DCACHE-miss load PCs** — cover 65.6% of 12,258 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff31a90f9` | 2,574 | 2,191 | 1,838 | 2,020 | 2,150 | 2,054 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (7%), 0 (9%) |
| 2 | `0x7ffff31a9100` | 1,837 | 1,477 | 56 | 1,438 | 1,641 | 1,587 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (6%), 0 (7%) |
| 3 | `0x7ffff31a910c` | 1,560 | 1,360 | 305 | 1,346 | 1,450 | 1,410 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (5%), 0 (6%) |
| 4 | `0x7ffff31a9118` | 1,482 | 1,345 | 362 | 1,336 | 1,395 | 1,357 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (5%), 0 (6%) |
| 5 | `0x7ffff31a8de2` | 2,066 | 368 | 1 | 346 | 1,893 | 1,817 | unknown | addr from load 0x7ffff31a8dc4 | same | +48 (4%) |
| 6 | `0x7ffff31a8ded` | 1,618 | 344 | 0 | 339 | 1,557 | 1,507 | unknown | addr from load 0x7ffff31a8dc4 | same | +48 (3%) |
| 7 | `0x7ffff31a8e32` | 1,443 | 242 | 0 | 239 | 1,426 | 1,387 | unknown | addr from load 0x7ffff31a8dc4 | same | +48 (3%) |
| 8 | `0x7ffff319f703` | 3,266 | 239 | 1 | 0 | 207 | 59 | unknown | addr from load 0x7ffff319f446 | same | +8 (5%) |
| 9 | `0x7ffff31a8e11` | 1,618 | 238 | 0 | 233 | 1,557 | 1,507 | unknown | addr from load 0x7ffff31a8dc4 | same | +48 (3%) |
| 10 | `0x7ffff31a8e22` | 1,618 | 238 | 0 | 233 | 1,557 | 1,507 | unknown | addr from load 0x7ffff31a8dc4 | same | +48 (3%) |

**Top-10 MLC-miss load PCs** — cover 99.3% of 2,666 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff31a90f9` | 2,574 | 2,191 | 1,838 | 2,020 | 2,150 | 2,054 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (7%), 0 (9%) |
| 2 | `0x7ffff31a9118` | 1,482 | 1,345 | 362 | 1,336 | 1,395 | 1,357 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (5%), 0 (6%) |
| 3 | `0x7ffff31a910c` | 1,560 | 1,360 | 305 | 1,346 | 1,450 | 1,410 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (5%), 0 (6%) |
| 4 | `0x7ffff31a9100` | 1,837 | 1,477 | 56 | 1,438 | 1,641 | 1,587 | unknown | addr from load 0x7ffff31a90e0 | unknown | +48 (6%), 0 (7%) |
| 5 | `0x7ffff31a914f` | 1,110 | 86 | 49 | 67 | 809 | 774 | unknown | addr from load 0x7ffff31a90e0 | unknown | -48 (4%), 0 (13%) |
| 6 | `0x7ffff31a224f` | 1,414 | 111 | 16 | 13 | 56 | 56 | constant |  | unknown | -192104 (1%), 0 (71%) |
| 7 | `0x7ffff31a0c25` | 1,414 | 112 | 14 | 12 | 56 | 56 | constant |  | unknown | -192104 (1%), 0 (71%) |
| 8 | `0x7ffff31a1b59` | 1,142 | 82 | 4 | 9 | 46 | 46 | constant |  | unknown | +192104 (1%), 0 (71%) |
| 9 | `0x7ffff31a59c4` | 993 | 13 | 3 | 1 | 278 | 33 | unknown | addr from load 0x7ffff31a4f01 | same | +4 (30%) |
| 10 | `0x7ffff31a5a60` | 12,946 | 96 | 1 | 9 | 439 | 37 | stride | +4B | same | +4 (96%) |

## exchange2_r  (simpoints: 141811, 30781, 41002)


**Top-10 DCACHE-miss load PCs** — cover 100.0% of 0 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3dd0a14` | 1 | 0 | 0 | 0 | 1 | 0 | unknown |  | same | +4 (83%) |
| 2 | `0x7ffff3dd0790` | 0 | 0 | 0 | 0 | 0 | 0 | unknown |  | same | - |

**Top-10 MLC-miss load PCs** — cover 100.0% of 0 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3dd0a14` | 1 | 0 | 0 | 0 | 1 | 0 | unknown |  | same | +4 (83%) |
| 2 | `0x7ffff3dd0790` | 0 | 0 | 0 | 0 | 0 | 0 | unknown |  | same | - |

## gcc_r  (simpoints: 17210, 18096, 2258)


**Top-10 DCACHE-miss load PCs** — cover 19.5% of 124,531 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeef320d0` | 21,460 | 10,992 | 15 | 1 | 10,592 | 1,337 | stride | -8B | same | -8 (100%) |
| 2 | `0x7fffeef326c0` | 4,998 | 3,258 | 418 | 1,545 | 2,636 | 392 | stride | +8B | same | +8 (97%) |
| 3 | `0x7fffeee071cc` | 2,272 | 1,847 | 0 | 0 | 379 | 379 | next_line | +64B | same | +64 (96%) |
| 4 | `0x7fffeee071c7` | 2,272 | 1,653 | 1 | 0 | 379 | 379 | next_line | +64B | same | +64 (96%) |
| 5 | `0x7fffeede490f` | 1,711 | 1,603 | 1 | 0 | 459 | 459 | next_line | +64B | same | +64 (84%) |
| 6 | `0x7fffeede48f6` | 1,494 | 1,374 | 0 | 0 | 386 | 386 | next_line | +64B | same | +64 (96%) |
| 7 | `0x7fffef40f656` | 1,743 | 962 | 109 | 223 | 299 | 257 | unknown | ptr-chase | same | -40 (38%) |
| 8 | `0x7fffeee03430` | 1,159 | 954 | 0 | 0 | 430 | 430 | next_line | +64B | same | +64 (82%) |
| 9 | `0x7fffef40f650` | 1,746 | 804 | 214 | 193 | 299 | 256 | unknown | addr from load 0x7fffef40f656 | same | -40 (38%) |
| 10 | `0x7fffeee0b8e0` | 923 | 780 | 0 | 0 | 437 | 437 | next_line | +64B | same | +64 (89%) |

**Top-10 MLC-miss load PCs** — cover 36.8% of 4,447 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeef326c0` | 4,998 | 3,258 | 418 | 1,545 | 2,636 | 392 | stride | +8B | same | +8 (97%) |
| 2 | `0x7ffff73879d0` | 637 | 508 | 311 | 258 | 406 | 399 | unknown | addr from load 0x7ffff7387a24 | same | +96 (0%) |
| 3 | `0x7fffef40f650` | 1,746 | 804 | 214 | 193 | 299 | 256 | unknown | addr from load 0x7fffef40f656 | same | -40 (38%) |
| 4 | `0x7ffff738a564` | 422 | 259 | 117 | 19 | 81 | 81 | unknown | addr from load 0x7ffff738a560 | same | -4986432 (2%) |
| 5 | `0x7fffef40f656` | 1,743 | 962 | 109 | 223 | 299 | 257 | unknown | ptr-chase | same | -40 (38%) |
| 6 | `0x7fffef1c2174` | 123 | 112 | 104 | 66 | 114 | 114 | unknown | addr from load 0x7fffef1c21a7 | same | -96 (11%) |
| 7 | `0x7ffff7389ade` | 249 | 159 | 100 | 92 | 166 | 159 | unknown | addr from load 0x7ffff7389ada | same | +128 (0%) |
| 8 | `0x7ffff738c1fe` | 1,421 | 501 | 94 | 41 | 396 | 393 | unknown | addr from load 0x7ffff738c1f7 | unknown | +317638800 (0%), 0 (12%) |
| 9 | `0x7ffff738c6f0` | 2,193 | 511 | 86 | 56 | 621 | 598 | unknown |  | unknown | -96 (0%), 0 (8%) |
| 10 | `0x7ffff738a7c1` | 579 | 418 | 84 | 10 | 87 | 87 | unknown | addr from load 0x7ffff738a7bd | same | -4896 (3%) |

## gcc_r_2  (simpoints: 10399, 20812, 2707)


**Top-10 DCACHE-miss load PCs** — cover 13.4% of 101,244 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeeee2140` | 1,722 | 1,722 | 1,150 | 0 | 861 | 861 | unknown | addr from load 0x7fffeeee213c | same | +1104 (33%) |
| 2 | `0x7fffeeee2146` | 1,722 | 1,722 | 1,315 | 0 | 1,722 | 1,722 | unknown | addr from load 0x7fffeeee2081 | same | +1104 (33%) |
| 3 | `0x7fffeeee213c` | 1,722 | 1,525 | 391 | 0 | 861 | 357 | unknown | addr from load 0x7fffeeee20a8 | same | +8 (33%) |
| 4 | `0x7fffeee071cc` | 1,467 | 1,400 | 0 | 0 | 162 | 162 | next_line | +64B | same | +64 (96%) |
| 5 | `0x7fffeee071c7` | 1,467 | 1,399 | 0 | 0 | 162 | 162 | next_line | +64B | same | +64 (96%) |
| 6 | `0x7fffeef326c0` | 1,889 | 1,347 | 151 | 719 | 1,010 | 152 | stride | +8B | same | +8 (97%) |
| 7 | `0x7fffef275840` | 7,150 | 1,264 | 561 | 0 | 734 | 717 | unknown |  | unknown | +10411057744 (12%), 0 (16%) |
| 8 | `0x7fffeef423ba` | 7,150 | 1,183 | 0 | 0 | 742 | 721 | unknown |  | unknown | +10411057744 (12%), 0 (16%) |
| 9 | `0x7fffeecb71be` | 1,012 | 982 | 172 | 0 | 522 | 522 | unknown | addr from load 0x7fffeeee22e9 | same | +840 (4%) |
| 10 | `0x7fffeecb71a7` | 1,018 | 982 | 1 | 0 | 523 | 522 | unknown | addr from load 0x7fffeeee22e9 | same | +840 (4%) |

**Top-10 MLC-miss load PCs** — cover 58.1% of 10,335 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeeee2146` | 1,722 | 1,722 | 1,315 | 0 | 1,722 | 1,722 | unknown | addr from load 0x7fffeeee2081 | same | +1104 (33%) |
| 2 | `0x7fffeeee2140` | 1,722 | 1,722 | 1,150 | 0 | 861 | 861 | unknown | addr from load 0x7fffeeee213c | same | +1104 (33%) |
| 3 | `0x7fffeeee22f1` | 982 | 982 | 678 | 0 | 518 | 518 | unknown | addr from load 0x7fffeeee22e9 | same | +840 (4%) |
| 4 | `0x7fffeeee22e9` | 982 | 950 | 643 | 0 | 518 | 510 | unknown | addr from load 0x7fffeeee22cc | same | -192 (9%) |
| 5 | `0x7fffef275840` | 7,150 | 1,264 | 561 | 0 | 734 | 717 | unknown |  | unknown | +10411057744 (12%), 0 (16%) |
| 6 | `0x7fffeeee213c` | 1,722 | 1,525 | 391 | 0 | 861 | 357 | unknown | addr from load 0x7fffeeee20a8 | same | +8 (33%) |
| 7 | `0x7fffeeee22cc` | 973 | 607 | 380 | 0 | 514 | 320 | unknown | addr from load 0x7fffeeee22c5 | same | +16 (18%) |
| 8 | `0x7fffeef423d8` | 2,947 | 532 | 370 | 0 | 288 | 285 | unknown | addr from load 0x7fffeef423d4 | unknown | +64 (13%), 0 (18%) |
| 9 | `0x7fffeecb5a25` | 1,780 | 425 | 294 | 0 | 265 | 264 | unknown | addr from load 0x7fffeecb5a04 | unknown | +73897640 (0%), 0 (15%) |
| 10 | `0x7ffff74d69d0` | 322 | 276 | 226 | 191 | 269 | 267 | unknown | addr from load 0x7ffff74d6a24 | same | +267422944 (0%) |

## gcc_r_3  (simpoints: 14493, 2198, 9591)


**Top-10 DCACHE-miss load PCs** — cover 77.7% of 572,806 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeecc08de` | 125,496 | 122,277 | 26,506 | 3,752 | 29,722 | 18,776 | stride | +40B | same | +40 (93%) |
| 2 | `0x7fffeecc08f8` | 125,496 | 121,816 | 4,589 | 3,583 | 29,722 | 18,777 | stride | +40B | same | +40 (93%) |
| 3 | `0x7fffeecc08c5` | 126,106 | 106,654 | 47,967 | 2,961 | 29,661 | 18,734 | stride | +40B | same | +40 (94%) |
| 4 | `0x7fffeecc08b6` | 126,333 | 76,387 | 351 | 2,277 | 29,818 | 18,839 | stride | +40B | same | +40 (93%) |
| 5 | `0x7fffeef320d0` | 6,109 | 4,004 | 82 | 0 | 4,307 | 547 | stride | -8B | same | -8 (99%) |
| 6 | `0x7fffef3aa996` | 3,348 | 3,216 | 2,995 | 1,064 | 577 | 577 | unknown | addr from load 0x7fffef3aa98c | same | +72 (36%) |
| 7 | `0x7fffef3aa9a5` | 3,348 | 3,134 | 789 | 1,035 | 577 | 577 | unknown | addr from load 0x7fffef3aa98c | same | +72 (36%) |
| 8 | `0x7fffef3aaa8f` | 3,038 | 2,577 | 45 | 875 | 575 | 575 | unknown | addr from load 0x7fffef3aa98c | same | +72 (25%) |
| 9 | `0x7fffef3aaa0c` | 3,038 | 2,459 | 5 | 867 | 575 | 575 | unknown | addr from load 0x7fffef3aa98c | same | +72 (25%) |
| 10 | `0x7fffef3aa98c` | 3,348 | 2,335 | 1,924 | 650 | 577 | 335 | unknown | addr from load 0x7fffef3aa983 | same | +8 (38%) |

**Top-10 MLC-miss load PCs** — cover 92.7% of 94,545 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeecc08c5` | 126,106 | 106,654 | 47,967 | 2,961 | 29,661 | 18,734 | stride | +40B | same | +40 (94%) |
| 2 | `0x7fffeecc08de` | 125,496 | 122,277 | 26,506 | 3,752 | 29,722 | 18,776 | stride | +40B | same | +40 (93%) |
| 3 | `0x7fffeecc08f8` | 125,496 | 121,816 | 4,589 | 3,583 | 29,722 | 18,777 | stride | +40B | same | +40 (93%) |
| 4 | `0x7fffef3aa996` | 3,348 | 3,216 | 2,995 | 1,064 | 577 | 577 | unknown | addr from load 0x7fffef3aa98c | same | +72 (36%) |
| 5 | `0x7fffef3aa98c` | 3,348 | 2,335 | 1,924 | 650 | 577 | 335 | unknown | addr from load 0x7fffef3aa983 | same | +8 (38%) |
| 6 | `0x7fffef3aa9eb` | 3,038 | 1,775 | 1,474 | 433 | 575 | 271 | unknown | addr from load 0x7fffef3aaa8f | same | +4 (27%) |
| 7 | `0x7fffef3aa9a5` | 3,348 | 3,134 | 789 | 1,035 | 577 | 577 | unknown | addr from load 0x7fffef3aa98c | same | +72 (36%) |
| 8 | `0x7fffeecc0857` | 1,287 | 485 | 482 | 238 | 158 | 145 | unknown |  | unknown | +256 (5%), 0 (13%) |
| 9 | `0x7fffeecbe2e9` | 8,052 | 549 | 449 | 225 | 321 | 271 | constant |  | unknown | -144 (2%), 0 (66%) |
| 10 | `0x7fffeecc0869` | 1,228 | 445 | 440 | 228 | 151 | 143 | unknown | addr from load 0x7fffeecc0857 | unknown | +280 (4%), 0 (10%) |

## gcc_r_4  (simpoints: 1754, 1886, 7196)


**Top-10 DCACHE-miss load PCs** — cover 12.8% of 216,378 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffef405f27` | 7,797 | 7,794 | 6,618 | 3 | 2,984 | 2,984 | indirect | idx load 0x7fffef405f20 | same | +448 (16%) |
| 2 | `0x7fffeede490f` | 4,010 | 3,946 | 2,124 | 304 | 2,405 | 2,405 | next_line | +64B | same | +64 (86%) |
| 3 | `0x7fffeede48f6` | 3,541 | 3,441 | 12 | 285 | 2,170 | 2,170 | next_line | +64B | same | +64 (97%) |
| 4 | `0x7fffef405fa1` | 4,891 | 2,581 | 1,980 | 29 | 1,949 | 1,485 | stride | +48B | same | +48 (95%) |
| 5 | `0x7fffef405f20` | 7,797 | 2,498 | 778 | 0 | 2,984 | 373 | stride | +8B | same | +8 (100%) |
| 6 | `0x7fffeee03430` | 1,707 | 1,675 | 354 | 121 | 1,555 | 1,555 | next_line | +64B | same | +64 (86%) |
| 7 | `0x7fffef2258af` | 4,174 | 1,602 | 511 | 10 | 1,747 | 1,299 | unknown | addr from load 0x7fffef225925 | same | -24 (10%) |
| 8 | `0x7fffeee03358` | 1,712 | 1,568 | 919 | 136 | 1,558 | 1,558 | next_line | +64B | same | +64 (86%) |
| 9 | `0x7fffeede4902` | 3,541 | 1,364 | 247 | 100 | 2,170 | 318 | stride | +8B | same | +8 (98%) |
| 10 | `0x7fffeede42d9` | 1,790 | 1,332 | 119 | 7 | 1,189 | 1,189 | unknown |  | same | -72 (13%) |

**Top-10 MLC-miss load PCs** — cover 45.8% of 34,901 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffef405f27` | 7,797 | 7,794 | 6,618 | 3 | 2,984 | 2,984 | indirect | idx load 0x7fffef405f20 | same | +448 (16%) |
| 2 | `0x7fffeede490f` | 4,010 | 3,946 | 2,124 | 304 | 2,405 | 2,405 | next_line | +64B | same | +64 (86%) |
| 3 | `0x7fffef405fa1` | 4,891 | 2,581 | 1,980 | 29 | 1,949 | 1,485 | stride | +48B | same | +48 (95%) |
| 4 | `0x7fffef405faa` | 4,891 | 1,220 | 945 | 14 | 1,949 | 1,487 | stride | +48B | same | +48 (95%) |
| 5 | `0x7fffeee03358` | 1,712 | 1,568 | 919 | 136 | 1,558 | 1,558 | next_line | +64B | same | +64 (86%) |
| 6 | `0x7fffef38cc9c` | 1,276 | 832 | 819 | 567 | 1,276 | 1,276 | indirect | idx load 0x7fffef38cc98 | same | +80 (22%) |
| 7 | `0x7fffef405f20` | 7,797 | 2,498 | 778 | 0 | 2,984 | 373 | stride | +8B | same | +8 (100%) |
| 8 | `0x7fffef38ba9b` | 994 | 992 | 766 | 562 | 994 | 994 | next_line | +64B | same | +64 (77%) |
| 9 | `0x7fffef38cc98` | 1,276 | 532 | 514 | 415 | 1,276 | 743 | stride | +24B | same | +24 (54%) |
| 10 | `0x7fffef2258af` | 4,174 | 1,602 | 511 | 10 | 1,747 | 1,299 | unknown | addr from load 0x7fffef225925 | same | -24 (10%) |

## gcc_r_5  (simpoints: 1956, 2025, 2083)


**Top-10 DCACHE-miss load PCs** — cover 23.2% of 162,721 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff75cc963` | 69,340 | 14,461 | 0 | 0 | 13,929 | 219 | stride | +1B | same | +1 (100%) |
| 2 | `0x7fffeee03b8c` | 3,233 | 3,231 | 2,828 | 9 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 3 | `0x7fffeeeded32` | 3,231 | 3,196 | 1,781 | 17 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 4 | `0x7fffeee071cc` | 2,870 | 2,834 | 1,526 | 96 | 2,870 | 2,870 | next_line | +64B | same | +64 (96%) |
| 5 | `0x7fffeee03b9f` | 3,233 | 2,749 | 246 | 7 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 6 | `0x7fffeee03bc2` | 3,231 | 2,737 | 33 | 7 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 7 | `0x7fffeee071c7` | 2,870 | 2,698 | 1,276 | 94 | 2,870 | 2,870 | next_line | +64B | same | +64 (96%) |
| 8 | `0x7fffeeeded23` | 3,233 | 2,691 | 1,328 | 16 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 9 | `0x7fffeee071bf` | 2,933 | 1,622 | 336 | 282 | 2,933 | 431 | stride | +8B | same | +8 (98%) |
| 10 | `0x7fffeef320d0` | 1,878 | 1,524 | 0 | 0 | 324 | 49 | stride | -8B | same | -8 (97%) |

**Top-10 MLC-miss load PCs** — cover 35.9% of 30,559 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffeee03b8c` | 3,233 | 3,231 | 2,828 | 9 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 2 | `0x7fffeeeded32` | 3,231 | 3,196 | 1,781 | 17 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 3 | `0x7fffeee071cc` | 2,870 | 2,834 | 1,526 | 96 | 2,870 | 2,870 | next_line | +64B | same | +64 (96%) |
| 4 | `0x7fffeeeded23` | 3,233 | 2,691 | 1,328 | 16 | 3,231 | 3,231 | next_line | +64B | same | +64 (87%) |
| 5 | `0x7fffeee071c7` | 2,870 | 2,698 | 1,276 | 94 | 2,870 | 2,870 | next_line | +64B | same | +64 (96%) |
| 6 | `0x7fffeeedfe6d` | 871 | 782 | 545 | 1 | 871 | 871 | indirect | idx load 0x7fffeeedfe64 | same | +72 (43%) |
| 7 | `0x7fffeed7dc54` | 2,538 | 725 | 492 | 8 | 1,430 | 828 | unknown | addr from load 0x7fffeed7dcb8 | same | -24 (4%) |
| 8 | `0x7fffeeedda4d` | 1,259 | 708 | 453 | 2 | 870 | 870 | stride | +72B | same | +72 (54%) |
| 9 | `0x7fffeee0630a` | 652 | 512 | 407 | 0 | 652 | 652 | unknown | addr from load 0x7fffeee0633c | same | +72 (24%) |
| 10 | `0x7fffef2493c0` | 415 | 400 | 348 | 19 | 415 | 415 | next_line | +64B | same | +64 (88%) |

## leela_r  (simpoints: 148156, 207092, 42427)


**Top-10 DCACHE-miss load PCs** — cover 63.9% of 34,719 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3843922` | 16,709 | 6,883 | 86 | 68 | 4,829 | 1,292 | unknown | addr from load 0x7ffff383b7f4 | same | +1052672 (0%) |
| 2 | `0x7ffff384ffff` | 8,664 | 3,276 | 9 | 1 | 505 | 505 | stride | -64B | same | -64 (54%) |
| 3 | `0x7ffff384fff8` | 8,664 | 2,351 | 4 | 0 | 505 | 505 | stride | -64B | same | -64 (54%) |
| 4 | `0x7ffff384ff60` | 8,804 | 1,858 | 0 | 0 | 510 | 510 | stride | -64B | same | -64 (54%) |
| 5 | `0x7ffff384ff6c` | 8,804 | 1,812 | 0 | 1 | 510 | 510 | stride | -64B | same | -64 (54%) |
| 6 | `0x7ffff722eb6c` | 1,943 | 1,237 | 0 | 0 | 92 | 84 | stride | -128B | same | -128 (85%) |
| 7 | `0x7ffff722eb68` | 1,943 | 1,234 | 0 | 0 | 92 | 83 | stride | -128B | same | -128 (85%) |
| 8 | `0x7ffff3850960` | 2,484 | 1,208 | 0 | 0 | 248 | 248 | unknown | addr from load 0x7ffff3850978 | same | -64 (30%) |
| 9 | `0x7ffff722eb71` | 1,943 | 1,205 | 0 | 0 | 92 | 83 | stride | -128B | same | -128 (85%) |
| 10 | `0x7ffff3850978` | 2,034 | 1,120 | 0 | 0 | 248 | 248 | unknown | ptr-chase | same | -64 (20%) |

**Top-10 MLC-miss load PCs** — cover 96.3% of 137 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3843922` | 16,709 | 6,883 | 86 | 68 | 4,829 | 1,292 | unknown | addr from load 0x7ffff383b7f4 | same | +1052672 (0%) |
| 2 | `0x7ffff3847d17` | 166 | 41 | 16 | 18 | 26 | 26 | unknown | addr from load 0x7ffff3847cef | same | -463792 (8%) |
| 3 | `0x7ffff384ffff` | 8,664 | 3,276 | 9 | 1 | 505 | 505 | stride | -64B | same | -64 (54%) |
| 4 | `0x7ffff3824def` | 139 | 61 | 5 | 5 | 22 | 15 | unknown | addr from load 0x7ffff384fd04 | same | +3488 (10%) |
| 5 | `0x7ffff384fff8` | 8,664 | 2,351 | 4 | 0 | 505 | 505 | stride | -64B | same | -64 (54%) |
| 6 | `0x7ffff71388af` | 24 | 10 | 3 | 3 | 5 | 5 | unknown | addr from load 0x7ffff713b7db | unknown | +89568 (26%), 0 (7%) |
| 7 | `0x7ffff3824d70` | 139 | 106 | 3 | 3 | 20 | 14 | unknown | addr from load 0x7ffff384fd04 | same | -40 (10%) |
| 8 | `0x7ffff713b5c6` | 6 | 3 | 3 | 3 | 6 | 6 | unknown | addr from load 0x7ffff713b2b8 | same | +832 (13%) |
| 9 | `0x7ffff3847d31` | 6 | 2 | 2 | 2 | 5 | 5 | unknown | addr from load 0x7ffff3847cef | same | -445200 (10%) |
| 10 | `0x7ffff713b2b8` | 11 | 2 | 1 | 1 | 5 | 3 | unknown | addr from load 0x7ffff713b264 | unknown | +16 (22%), 0 (34%) |

## mcf_r  (simpoints: 19408, 85716, 93581)


**Top-10 DCACHE-miss load PCs** — cover 83.0% of 881,104 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3da9d64` | 101,539 | 101,539 | 91,918 | 15,788 | 101,539 | 101,539 | stride | +72B | same | +72 (100%) |
| 2 | `0x7ffff3da9d7a` | 100,566 | 100,248 | 3,095 | 15,054 | 100,566 | 100,566 | stride | +72B | same | +72 (99%) |
| 3 | `0x7ffff3da9d6f` | 100,566 | 97,832 | 12,482 | 14,918 | 100,566 | 100,566 | stride | +72B | same | +72 (99%) |
| 4 | `0x7ffff3da9d73` | 100,565 | 95,170 | 6,611 | 14,768 | 100,565 | 100,565 | stride | +72B | same | +72 (99%) |
| 5 | `0x7ffff3da9d77` | 100,565 | 88,167 | 23,397 | 5,319 | 6,288 | 6,288 | indirect | idx load 0x7ffff3da9d6f | same | +1587456 (0%) |
| 6 | `0x7ffff3da9d7e` | 100,566 | 81,634 | 8,737 | 4,598 | 4,734 | 4,734 | indirect | idx load 0x7ffff3da9d7a | indirect idx load 0x7ffff3da9d7a | +104 (3%), 0 (14%) |
| 7 | `0x7ffff3da80c3` | 45,364 | 45,364 | 44,343 | 29,193 | 3,615 | 3,615 | stride | -216B | same | -216 (100%) |
| 8 | `0x7ffff3da80ce` | 45,364 | 45,359 | 33,379 | 28,739 | 3,615 | 3,615 | stride | -216B | same | -216 (100%) |
| 9 | `0x7ffff3da80dd` | 42,134 | 40,615 | 38,130 | 20,088 | 3,369 | 3,369 | stride | -104B | same | -104 (98%) |
| 10 | `0x7ffff3da9b53` | 192,538 | 35,617 | 15 | 0 | 799 | 645 | unknown | addr from load 0x7ffff3da9b47 | same | +10016 (0%) |

**Top-10 MLC-miss load PCs** — cover 97.1% of 298,489 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3da9d64` | 101,539 | 101,539 | 91,918 | 15,788 | 101,539 | 101,539 | stride | +72B | same | +72 (100%) |
| 2 | `0x7ffff3da80c3` | 45,364 | 45,364 | 44,343 | 29,193 | 3,615 | 3,615 | stride | -216B | same | -216 (100%) |
| 3 | `0x7ffff3da80dd` | 42,134 | 40,615 | 38,130 | 20,088 | 3,369 | 3,369 | stride | -104B | same | -104 (98%) |
| 4 | `0x7ffff3da80ce` | 45,364 | 45,359 | 33,379 | 28,739 | 3,615 | 3,615 | stride | -216B | same | -216 (100%) |
| 5 | `0x7ffff3da9d77` | 100,565 | 88,167 | 23,397 | 5,319 | 6,288 | 6,288 | indirect | idx load 0x7ffff3da9d6f | same | +1587456 (0%) |
| 6 | `0x7ffff3da80bd` | 45,364 | 22,685 | 19,557 | 1,108 | 3,615 | 1,808 | stride | -32B | same | -32 (100%) |
| 7 | `0x7ffff3da9d6f` | 100,566 | 97,832 | 12,482 | 14,918 | 100,566 | 100,566 | stride | +72B | same | +72 (99%) |
| 8 | `0x7ffff3da80ca` | 45,364 | 33,754 | 11,180 | 20,731 | 3,615 | 3,615 | stride | -104B | same | -104 (100%) |
| 9 | `0x7ffff3da9d7e` | 100,566 | 81,634 | 8,737 | 4,598 | 4,734 | 4,734 | indirect | idx load 0x7ffff3da9d7a | indirect idx load 0x7ffff3da9d7a | +104 (3%), 0 (14%) |
| 10 | `0x7ffff3da9d73` | 100,565 | 95,170 | 6,611 | 14,768 | 100,565 | 100,565 | stride | +72B | same | +72 (99%) |

## omnetpp_r  (simpoints: 2420, 89111)


**Top-10 DCACHE-miss load PCs** — cover 27.8% of 281,833 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff13aa5d3` | 49,541 | 15,320 | 5,310 | 3,076 | 7,211 | 7,211 | unknown | addr from load 0x7ffff13aa5d0 | same | +7312 (1%) |
| 2 | `0x7ffff13aa5c2` | 49,850 | 15,203 | 5,399 | 3,070 | 7,121 | 7,121 | unknown | addr from load 0x7ffff13aa5bf | same | +7312 (2%) |
| 3 | `0x7ffff13aa5bf` | 49,850 | 10,656 | 2,616 | 995 | 3,665 | 1,477 | unknown | addr from load 0x7ffff13aa580 | same | +32 (7%) |
| 4 | `0x7ffff13aa5d0` | 49,541 | 10,524 | 62 | 995 | 3,665 | 1,477 | unknown | addr from load 0x7ffff13aa580 | same | +32 (7%) |
| 5 | `0x7ffff134fd22` | 5,218 | 5,087 | 1,576 | 4,376 | 5,003 | 5,003 | unknown |  | same | +416 (1%) |
| 6 | `0x7ffff13aa680` | 25,308 | 4,585 | 102 | 1,056 | 5,855 | 5,855 | unknown | addr from load 0x7ffff13aa5d0 | same | +14624 (2%) |
| 7 | `0x7ffff75131d3` | 6,089 | 4,379 | 4,301 | 4,138 | 4,515 | 4,515 | unknown | addr from load 0x7ffff75131c4 | same | +7070240 (0%) |
| 8 | `0x7ffff147fe90` | 4,266 | 4,266 | 4,255 | 4,079 | 4,129 | 4,129 | unknown | addr from load 0x7ffff141ff9b | same | +608 (22%) |
| 9 | `0x7ffff141f843` | 4,266 | 4,235 | 4,129 | 3,137 | 4,129 | 4,129 | unknown |  | same | +176 (37%) |
| 10 | `0x7ffff141ff3f` | 4,266 | 4,217 | 2,578 | 3,074 | 4,129 | 4,129 | unknown |  | same | +176 (37%) |

**Top-10 MLC-miss load PCs** — cover 40.2% of 89,491 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff13aa5c2` | 49,850 | 15,203 | 5,399 | 3,070 | 7,121 | 7,121 | unknown | addr from load 0x7ffff13aa5bf | same | +7312 (2%) |
| 2 | `0x7ffff13aa5d3` | 49,541 | 15,320 | 5,310 | 3,076 | 7,211 | 7,211 | unknown | addr from load 0x7ffff13aa5d0 | same | +7312 (1%) |
| 3 | `0x7ffff75131d3` | 6,089 | 4,379 | 4,301 | 4,138 | 4,515 | 4,515 | unknown | addr from load 0x7ffff75131c4 | same | +7070240 (0%) |
| 4 | `0x7ffff147fe90` | 4,266 | 4,266 | 4,255 | 4,079 | 4,129 | 4,129 | unknown | addr from load 0x7ffff141ff9b | same | +608 (22%) |
| 5 | `0x7ffff141f843` | 4,266 | 4,235 | 4,129 | 3,137 | 4,129 | 4,129 | unknown |  | same | +176 (37%) |
| 6 | `0x7ffff1491f6e` | 3,858 | 3,840 | 2,646 | 1,764 | 1,850 | 1,850 | unknown | addr from load 0x7ffff147c6d5 | same | +5200 (35%) |
| 7 | `0x7ffff13aa5bf` | 49,850 | 10,656 | 2,616 | 995 | 3,665 | 1,477 | unknown | addr from load 0x7ffff13aa580 | same | +32 (7%) |
| 8 | `0x7ffff141ff3f` | 4,266 | 4,217 | 2,578 | 3,074 | 4,129 | 4,129 | unknown |  | same | +176 (37%) |
| 9 | `0x7ffff134fd9d` | 2,535 | 2,490 | 2,472 | 2,328 | 2,435 | 2,435 | unknown | addr from load 0x7ffff134fdce | same | +5200 (8%) |
| 10 | `0x7ffff149326e` | 7,716 | 3,839 | 2,238 | 1,571 | 1,850 | 1,850 | constant |  | unknown | +5200 (18%), 0 (50%) |

## perlbench_r  (simpoints: 109678, 52790, 67197)


**Top-10 DCACHE-miss load PCs** — cover 22.8% of 34,648 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3085530` | 11,161 | 4,386 | 2,866 | 2,201 | 3,162 | 3,132 | unknown |  | same | -72 (4%) |
| 2 | `0x7ffff3029a14` | 1,795 | 593 | 127 | 365 | 518 | 518 | unknown | addr from load 0x7ffff3029a0d | unknown | -296 (3%), 0 (21%) |
| 3 | `0x7ffff2fc5dc0` | 498 | 406 | 0 | 24 | 38 | 38 | unknown | addr from load 0x7ffff2fc5dc7 | same | +72 (9%) |
| 4 | `0x7ffff2fb1a9c` | 1,116 | 394 | 59 | 259 | 525 | 329 | unknown | addr from load 0x7ffff303195c | same | -24 (20%) |
| 5 | `0x7ffff2fb1ac6` | 1,094 | 390 | 8 | 257 | 523 | 326 | unknown | addr from load 0x7ffff303195c | same | -24 (20%) |
| 6 | `0x7ffff2fc5dd0` | 470 | 383 | 37 | 23 | 36 | 36 | unknown | addr from load 0x7ffff2fc5dc7 | same | +64 (9%) |
| 7 | `0x7ffff2fb1a83` | 1,119 | 376 | 202 | 239 | 527 | 331 | unknown | addr from load 0x7ffff303195c | same | -24 (20%) |
| 8 | `0x7ffff2fb1aa0` | 1,116 | 338 | 15 | 213 | 525 | 326 | unknown | addr from load 0x7ffff303195c | same | -24 (20%) |
| 9 | `0x7ffff2fb1aa5` | 1,116 | 324 | 158 | 183 | 525 | 187 | unknown | addr from load 0x7ffff2fb1a9c | same | -16 (32%) |
| 10 | `0x7ffff2fb1aca` | 1,094 | 323 | 11 | 183 | 522 | 184 | unknown | addr from load 0x7ffff2fb1ac6 | same | -16 (33%) |

**Top-10 MLC-miss load PCs** — cover 47.3% of 8,648 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3085530` | 11,161 | 4,386 | 2,866 | 2,201 | 3,162 | 3,132 | unknown |  | same | -72 (4%) |
| 2 | `0x7ffff2fb1a83` | 1,119 | 376 | 202 | 239 | 527 | 331 | unknown | addr from load 0x7ffff303195c | same | -24 (20%) |
| 3 | `0x7ffff2fb2124` | 1,310 | 319 | 195 | 166 | 258 | 245 | unknown | addr from load 0x7ffff2fb20f6 | same | -5497704 (6%) |
| 4 | `0x7ffff2fb1aa5` | 1,116 | 324 | 158 | 183 | 525 | 187 | unknown | addr from load 0x7ffff2fb1a9c | same | -16 (32%) |
| 5 | `0x7ffff3029a14` | 1,795 | 593 | 127 | 365 | 518 | 518 | unknown | addr from load 0x7ffff3029a0d | unknown | -296 (3%), 0 (21%) |
| 6 | `0x7ffff30318a9` | 455 | 227 | 120 | 92 | 219 | 219 | unknown | addr from load 0x7ffff30318a2 | same | +112 (18%) |
| 7 | `0x7ffff3029c09` | 300 | 266 | 116 | 215 | 267 | 267 | unknown | addr from load 0x7ffff3029bfe | same | +192 (21%) |
| 8 | `0x7ffff2fb20d3` | 1,002 | 230 | 111 | 98 | 186 | 186 | unknown | addr from load 0x7ffff2fb20c2 | same | -1408256 (14%) |
| 9 | `0x7ffff30318ad` | 455 | 163 | 102 | 61 | 219 | 218 | unknown | addr from load 0x7ffff30318a9 | same | +112 (14%) |
| 10 | `0x7ffff2fb20f6` | 1,002 | 187 | 91 | 46 | 213 | 126 | unknown | addr from load 0x7ffff2fb20f3 | same | +9676023704 (5%) |

## perlbench_r_2  (simpoints: 43154, 45284, 55827)


**Top-10 DCACHE-miss load PCs** — cover 34.1% of 90,207 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3085530` | 81,160 | 16,824 | 1 | 0 | 872 | 861 | unknown |  | same | -72 (14%) |
| 2 | `0x7ffff3029a14` | 7,410 | 2,686 | 0 | 0 | 147 | 147 | unknown | addr from load 0x7ffff3029a0d | unknown | -296 (2%), 0 (39%) |
| 3 | `0x7ffff303138c` | 20,359 | 2,424 | 0 | 0 | 195 | 189 | unknown | addr from load 0x7ffff3031350 | same | -56 (17%) |
| 4 | `0x7ffff303135e` | 20,409 | 2,301 | 0 | 0 | 197 | 194 | unknown | addr from load 0x7ffff3031350 | same | -56 (17%) |
| 5 | `0x7ffff3031378` | 20,409 | 2,287 | 0 | 0 | 197 | 188 | unknown | addr from load 0x7ffff3031350 | same | -56 (17%) |
| 6 | `0x7ffff303137e` | 5,303 | 950 | 0 | 0 | 86 | 84 | constant |  | unknown | +56 (6%), 0 (54%) |
| 7 | `0x7ffff3029dd0` | 1,755 | 885 | 0 | 0 | 58 | 58 | unknown | addr from load 0x7ffff3029dc2 | same | -72 (19%) |
| 8 | `0x7ffff2fb1aca` | 1,316 | 807 | 0 | 0 | 51 | 39 | unknown | addr from load 0x7ffff2fb1ac6 | same | -96 (9%) |
| 9 | `0x7ffff2fb1aa5` | 1,316 | 807 | 0 | 0 | 51 | 39 | unknown | addr from load 0x7ffff2fb1a9c | same | -96 (9%) |
| 10 | `0x7ffff2fb20b4` | 1,316 | 807 | 0 | 0 | 51 | 39 | unknown | addr from load 0x7ffff2fb20b0 | same | -96 (9%) |

**Top-10 MLC-miss load PCs** — cover 85.0% of 777 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff309292e` | 1,970 | 769 | 113 | 16 | 241 | 200 | unknown | addr from load 0x7ffff3092921 | unknown | +48 (10%), 0 (7%) |
| 2 | `0x7ffff302c602` | 97 | 97 | 97 | 2 | 97 | 97 | stride | +96B | same | +96 (93%) |
| 3 | `0x7ffff3091792` | 85 | 85 | 85 | 24 | 85 | 85 | stride | +128B | same | +128 (91%) |
| 4 | `0x7ffff3009230` | 81 | 81 | 80 | 41 | 81 | 80 | unknown | addr from load 0x7ffff300922c | same | +2064 (21%) |
| 5 | `0x7ffff302e9dd` | 92 | 91 | 80 | 41 | 92 | 87 | indirect | idx load 0x7ffff302e9c7 | same | +432 (0%) |
| 6 | `0x7ffff308590e` | 125 | 118 | 72 | 5 | 125 | 124 | stride | -96B | same | -96 (92%) |
| 7 | `0x7ffff30934ea` | 199 | 82 | 50 | 8 | 154 | 153 | unknown | addr from load 0x7ffff30934de | unknown | +96 (22%), 0 (22%) |
| 8 | `0x7ffff75cc97c` | 3,865 | 82 | 37 | 0 | 2,970 | 88 | stride | +1B | same | +1 (95%) |
| 9 | `0x7ffff30a151c` | 603 | 89 | 31 | 2 | 65 | 65 | unknown | addr from load 0x7ffff30a150c | unknown | +96 (37%), 0 (19%) |
| 10 | `0x7ffff30858ff` | 751 | 32 | 16 | 0 | 128 | 16 | stride | -8B | stride -8B | -8 (57%), 0 (22%) |

## perlbench_r_3  (simpoints: 12723, 51347, 67123)


**Top-10 DCACHE-miss load PCs** — cover 52.5% of 57,536 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff30766ff` | 15,993 | 12,154 | 6,045 | 10,363 | 6,619 | 6,080 | constant |  | unknown | +48 (2%), 0 (58%) |
| 2 | `0x7ffff302ce32` | 6,379 | 3,328 | 664 | 1,896 | 6,272 | 3,707 | unknown | addr from load 0x7ffff302cdf4 | same | +24 (42%) |
| 3 | `0x7ffff3083664` | 6,434 | 2,853 | 0 | 1,661 | 6,273 | 3,702 | unknown | addr from load 0x7ffff302cf1e | same | +24 (42%) |
| 4 | `0x7ffff302cdfc` | 6,379 | 2,853 | 2,742 | 1,661 | 6,272 | 3,701 | unknown | addr from load 0x7ffff302cdf4 | same | +24 (42%) |
| 5 | `0x7ffff302ce26` | 6,379 | 2,311 | 168 | 1,354 | 6,272 | 3,720 | unknown | addr from load 0x7ffff302cdf4 | same | +24 (42%) |
| 6 | `0x7ffff302ce29` | 6,379 | 1,806 | 1,804 | 1,662 | 6,271 | 1,809 | stride | +16B | same | +16 (80%) |
| 7 | `0x7ffff3085530` | 63,723 | 1,734 | 167 | 82 | 392 | 387 | unknown |  | same | -584 (10%) |
| 8 | `0x7ffff2f9707a` | 6,912 | 1,073 | 1,064 | 1,065 | 6,577 | 1,077 | stride | +8B | same | +8 (86%) |
| 9 | `0x7ffff30321fa` | 6,879 | 1,073 | 6 | 1,065 | 6,572 | 1,075 | stride | +8B | same | +8 (87%) |
| 10 | `0x7ffff75c5efe` | 2,584 | 997 | 46 | 39 | 269 | 269 | unknown | addr from load 0x7ffff309f6ed | same | -9344 (0%) |

**Top-10 MLC-miss load PCs** — cover 77.9% of 17,937 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff30766ff` | 15,993 | 12,154 | 6,045 | 10,363 | 6,619 | 6,080 | constant |  | unknown | +48 (2%), 0 (58%) |
| 2 | `0x7ffff302cdfc` | 6,379 | 2,853 | 2,742 | 1,661 | 6,272 | 3,701 | unknown | addr from load 0x7ffff302cdf4 | same | +24 (42%) |
| 3 | `0x7ffff302ce29` | 6,379 | 1,806 | 1,804 | 1,662 | 6,271 | 1,809 | stride | +16B | same | +16 (80%) |
| 4 | `0x7ffff2f9707a` | 6,912 | 1,073 | 1,064 | 1,065 | 6,577 | 1,077 | stride | +8B | same | +8 (86%) |
| 5 | `0x7ffff302ce32` | 6,379 | 3,328 | 664 | 1,896 | 6,272 | 3,707 | unknown | addr from load 0x7ffff302cdf4 | same | +24 (42%) |
| 6 | `0x7ffff2fb719a` | 518 | 504 | 427 | 331 | 507 | 507 | indirect | idx load 0x7ffff308a3ab | same | +9683006704 (0%) |
| 7 | `0x7ffff2fb2124` | 9,364 | 576 | 354 | 287 | 531 | 477 | constant |  | unknown | -238528 (0%), 0 (51%) |
| 8 | `0x7ffff2f9706c` | 6,913 | 306 | 293 | 275 | 309 | 303 | constant |  | unknown | +30016696 (0%), 0 (87%) |
| 9 | `0x7ffff3031140` | 6,942 | 304 | 293 | 266 | 309 | 309 | constant |  | unknown | +27611768 (0%), 0 (86%) |
| 10 | `0x7ffff2fb210a` | 7,340 | 425 | 292 | 255 | 428 | 428 | constant |  | unknown | +496 (0%), 0 (86%) |

## x264_r  (simpoints: 11255, 12295, 35371)


**Top-10 DCACHE-miss load PCs** — cover 39.1% of 20,867 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38f201d` | 122,518 | 3,252 | 289 | 2,069 | 50,269 | 1,251 | stride | +1B | same | +1 (89%) |
| 2 | `0x7ffff38f2018` | 122,518 | 2,354 | 231 | 1,365 | 48,244 | 1,236 | stride | +1B | same | +1 (89%) |
| 3 | `0x7ffff38fb070` | 5,186 | 437 | 370 | 344 | 4,559 | 644 | stride | +704B | same | +704 (82%) |
| 4 | `0x7ffff38ef924` | 5,063 | 374 | 78 | 231 | 4,880 | 117 | stride | +1B | same | +1 (88%) |
| 5 | `0x7ffff38ef6e9` | 8,275 | 337 | 0 | 0 | 8,275 | 134 | stride | +1B | same | +1 (100%) |
| 6 | `0x7ffff38efd28` | 3,733 | 312 | 283 | 276 | 3,021 | 395 | stride | +704B | same | +704 (54%) |
| 7 | `0x7ffff38ef91a` | 5,063 | 310 | 14 | 157 | 4,880 | 118 | stride | +1B | same | +1 (88%) |
| 8 | `0x7ffff38f22c8` | 5,100 | 305 | 53 | 305 | 4,896 | 192 | stride | +1B | same | +1 (94%) |
| 9 | `0x7ffff38faec0` | 5,186 | 244 | 189 | 214 | 4,549 | 594 | stride | +704B | same | +704 (82%) |
| 10 | `0x7ffff38faed9` | 5,186 | 242 | 14 | 213 | 4,549 | 593 | stride | +704B | same | +704 (82%) |

**Top-10 MLC-miss load PCs** — cover 77.2% of 2,365 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38fb070` | 5,186 | 437 | 370 | 344 | 4,559 | 644 | stride | +704B | same | +704 (82%) |
| 2 | `0x7ffff38f201d` | 122,518 | 3,252 | 289 | 2,069 | 50,269 | 1,251 | stride | +1B | same | +1 (89%) |
| 3 | `0x7ffff38efd28` | 3,733 | 312 | 283 | 276 | 3,021 | 395 | stride | +704B | same | +704 (54%) |
| 4 | `0x7ffff38f2018` | 122,518 | 2,354 | 231 | 1,365 | 48,244 | 1,236 | stride | +1B | same | +1 (89%) |
| 5 | `0x7ffff38faec0` | 5,186 | 244 | 189 | 214 | 4,549 | 594 | stride | +704B | same | +704 (82%) |
| 6 | `0x7ffff38efcf8` | 1,437 | 202 | 178 | 178 | 725 | 188 | unknown |  | same | +1344 (47%) |
| 7 | `0x7ffff38ff2d0` | 1,253 | 168 | 96 | 94 | 1,044 | 447 | stride | +1344B | same | +1344 (91%) |
| 8 | `0x7ffff38ef924` | 5,063 | 374 | 78 | 231 | 4,880 | 117 | stride | +1B | same | +1 (88%) |
| 9 | `0x7ffff73f2982` | 534 | 72 | 59 | 59 | 534 | 254 | stride | +1344B | same | +1344 (94%) |
| 10 | `0x7ffff38f22c8` | 5,100 | 305 | 53 | 305 | 4,896 | 192 | stride | +1B | same | +1 (94%) |

## x264_r_2  (simpoints: 104659, 45590, 98383)


**Top-10 DCACHE-miss load PCs** — cover 44.9% of 31,350 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38f201d` | 125,286 | 4,687 | 214 | 2,169 | 33,777 | 800 | stride | +1B | same | +1 (92%) |
| 2 | `0x7ffff38f2018` | 125,286 | 2,986 | 124 | 1,081 | 30,424 | 748 | stride | +1B | same | +1 (92%) |
| 3 | `0x7ffff38ef91a` | 29,067 | 1,782 | 48 | 406 | 4,891 | 184 | stride | +1B | same | +1 (84%) |
| 4 | `0x7ffff38ef924` | 29,067 | 1,760 | 73 | 461 | 4,891 | 192 | stride | +1B | same | +1 (84%) |
| 5 | `0x7ffff38ef90c` | 29,067 | 480 | 3 | 161 | 4,891 | 191 | stride | +1B | same | +1 (84%) |
| 6 | `0x7ffff38f6858` | 4,340 | 479 | 38 | 32 | 2,029 | 543 | stride | +1344B | same | +1344 (64%) |
| 7 | `0x7ffff38f6871` | 4,340 | 479 | 6 | 36 | 2,029 | 540 | stride | +1344B | same | +1344 (64%) |
| 8 | `0x7ffff38f68a7` | 4,340 | 477 | 15 | 57 | 2,029 | 534 | stride | +1344B | same | +1344 (64%) |
| 9 | `0x7ffff38f688c` | 4,340 | 475 | 8 | 43 | 2,029 | 534 | stride | +1344B | same | +1344 (64%) |
| 10 | `0x7ffff38f68c2` | 4,340 | 469 | 0 | 57 | 2,029 | 534 | stride | +1344B | same | +1344 (64%) |

**Top-10 MLC-miss load PCs** — cover 70.1% of 1,210 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38f201d` | 125,286 | 4,687 | 214 | 2,169 | 33,777 | 800 | stride | +1B | same | +1 (92%) |
| 2 | `0x7ffff38f2018` | 125,286 | 2,986 | 124 | 1,081 | 30,424 | 748 | stride | +1B | same | +1 (92%) |
| 3 | `0x7ffff38ff2d0` | 2,708 | 248 | 100 | 88 | 2,541 | 649 | stride | +1344B | same | +1344 (88%) |
| 4 | `0x7ffff38ff27d` | 1,970 | 100 | 79 | 78 | 1,941 | 378 | stride | +1344B | same | +1344 (94%) |
| 5 | `0x7ffff38ef924` | 29,067 | 1,760 | 73 | 461 | 4,891 | 192 | stride | +1B | same | +1 (84%) |
| 6 | `0x7ffff38efcf8` | 673 | 174 | 68 | 68 | 308 | 85 | unknown |  | same | +32 (49%) |
| 7 | `0x7ffff38ff623` | 2,708 | 159 | 65 | 103 | 2,452 | 583 | stride | +1344B | same | +1344 (88%) |
| 8 | `0x7ffff38ef91a` | 29,067 | 1,782 | 48 | 406 | 4,891 | 184 | stride | +1B | same | +1 (84%) |
| 9 | `0x7ffff38ff610` | 2,708 | 128 | 39 | 38 | 2,452 | 597 | stride | +1344B | same | +1344 (88%) |
| 10 | `0x7ffff38f6858` | 4,340 | 479 | 38 | 32 | 2,029 | 543 | stride | +1344B | same | +1344 (64%) |

## x264_r_3  (simpoints: 175247, 194540, 33181)


**Top-10 DCACHE-miss load PCs** — cover 49.1% of 26,702 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38f201d` | 133,786 | 4,072 | 247 | 2,610 | 32,186 | 977 | stride | +1B | same | +1 (91%) |
| 2 | `0x7ffff38f2018` | 133,786 | 3,790 | 229 | 2,269 | 30,944 | 975 | stride | +1B | same | +1 (91%) |
| 3 | `0x7ffff38ef924` | 23,516 | 1,141 | 74 | 569 | 4,443 | 157 | stride | +1B | same | +1 (83%) |
| 4 | `0x7ffff38ef91a` | 23,516 | 1,132 | 48 | 503 | 4,443 | 153 | stride | +1B | same | +1 (83%) |
| 5 | `0x7ffff38f688c` | 3,958 | 506 | 22 | 192 | 1,686 | 598 | stride | +1344B | same | +1344 (59%) |
| 6 | `0x7ffff38f68a7` | 3,958 | 505 | 7 | 199 | 1,686 | 595 | stride | +1344B | same | +1344 (59%) |
| 7 | `0x7ffff38f68c2` | 3,958 | 504 | 14 | 207 | 1,686 | 599 | stride | +1344B | same | +1344 (59%) |
| 8 | `0x7ffff38f6871` | 3,958 | 500 | 37 | 186 | 1,686 | 611 | stride | +1344B | same | +1344 (59%) |
| 9 | `0x7ffff38f68dd` | 3,958 | 481 | 8 | 214 | 1,686 | 602 | stride | +1344B | same | +1344 (59%) |
| 10 | `0x7ffff38f6858` | 3,958 | 478 | 148 | 151 | 1,686 | 618 | stride | +1344B | same | +1344 (59%) |

**Top-10 MLC-miss load PCs** — cover 66.7% of 1,628 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff38f201d` | 133,786 | 4,072 | 247 | 2,610 | 32,186 | 977 | stride | +1B | same | +1 (91%) |
| 2 | `0x7ffff38f2018` | 133,786 | 3,790 | 229 | 2,269 | 30,944 | 975 | stride | +1B | same | +1 (91%) |
| 3 | `0x7ffff38f6858` | 3,958 | 478 | 148 | 151 | 1,686 | 618 | stride | +1344B | same | +1344 (59%) |
| 4 | `0x7ffff38ff27d` | 1,045 | 118 | 109 | 109 | 1,045 | 224 | stride | +1344B | same | +1344 (94%) |
| 5 | `0x7ffff38ef924` | 23,516 | 1,141 | 74 | 569 | 4,443 | 157 | stride | +1B | same | +1 (83%) |
| 6 | `0x7ffff38efcf8` | 573 | 167 | 72 | 72 | 294 | 83 | unknown |  | same | +32 (48%) |
| 7 | `0x7ffff38efd28` | 743 | 143 | 55 | 55 | 498 | 77 | unknown |  | same | +672 (31%) |
| 8 | `0x7ffff38ff2d0` | 2,140 | 88 | 53 | 54 | 1,978 | 612 | stride | +1344B | same | +1344 (89%) |
| 9 | `0x7ffff38ff623` | 2,140 | 131 | 51 | 96 | 1,968 | 623 | stride | +1344B | same | +1344 (89%) |
| 10 | `0x7ffff38ef91a` | 23,516 | 1,132 | 48 | 503 | 4,443 | 153 | stride | +1B | same | +1 (83%) |

## xalancbmk_r  (simpoints: 104011, 14116, 44066)


**Top-10 DCACHE-miss load PCs** — cover 65.6% of 950,574 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffee8e7d64` | 146,563 | 127,825 | 3,674 | 85,405 | 119,380 | 16,501 | stride | +2B | same | +2 (89%) |
| 2 | `0x7fffee6cc2c0` | 364,301 | 63,973 | 443 | 0 | 363,783 | 11,529 | stride | +2B | same | +2 (100%) |
| 3 | `0x7fffee7ea580` | 98,353 | 60,695 | 0 | 41,475 | 80,495 | 13,672 | stride | +2B | same | +2 (83%) |
| 4 | `0x7fffee9b1f21` | 66,910 | 58,871 | 143 | 0 | 1,106 | 1,077 | unknown | addr from load 0x7fffee9b1f0d | same | +80 (10%) |
| 5 | `0x7fffee9b1f11` | 66,948 | 55,588 | 750 | 0 | 1,106 | 1,060 | unknown | addr from load 0x7fffee9b1f0d | same | +80 (10%) |
| 6 | `0x7fffee9b1f16` | 66,948 | 55,484 | 0 | 0 | 1,106 | 1,060 | unknown | addr from load 0x7fffee9b1f0d | same | +80 (10%) |
| 7 | `0x7fffee9b1f0d` | 66,948 | 51,305 | 755 | 1 | 1,106 | 1,032 | unknown | addr from load 0x7fffee9b1f00 | same | -80 (5%) |
| 8 | `0x7fffee9b1f00` | 66,775 | 49,987 | 391 | 0 | 1,106 | 1,023 | unknown | ptr-chase | same | -80 (5%) |
| 9 | `0x7fffee9d54ab` | 96,930 | 49,846 | 0 | 0 | 410 | 205 | stride | +32B | same | +32 (100%) |
| 10 | `0x7fffee9d5480` | 96,930 | 49,830 | 0 | 0 | 410 | 205 | stride | +32B | same | +32 (100%) |

**Top-10 MLC-miss load PCs** — cover 90.7% of 118,549 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7fffee8e7f12` | 16,548 | 16,544 | 16,460 | 13,085 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f0a | same | +480 (43%) |
| 2 | `0x7fffee8e7f7e` | 16,548 | 16,405 | 15,273 | 12,062 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f7a | same | +480 (43%) |
| 3 | `0x7fffee8e7f0a` | 16,548 | 14,958 | 14,752 | 11,536 | 13,572 | 13,572 | indirect | idx load 0x7fffee8e7f06 | same | +480 (24%) |
| 4 | `0x7fffee8e7cb9` | 16,548 | 14,901 | 14,682 | 10,052 | 13,572 | 13,571 | unknown | addr from load 0x7fffee8e7f7e | same | +480 (31%) |
| 5 | `0x7fffee8e7f71` | 16,548 | 14,291 | 12,230 | 9,996 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f68 | same | +480 (24%) |
| 6 | `0x7fffee8e7f8b` | 16,548 | 16,548 | 11,155 | 13,173 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f82 | same | +480 (43%) |
| 7 | `0x7fffee8e7f94` | 16,548 | 16,546 | 9,431 | 13,212 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f82 | same | +480 (43%) |
| 8 | `0x7fffee8e7f98` | 16,548 | 8,214 | 5,303 | 5,574 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f94 | same | +480 (43%) |
| 9 | `0x7fffee8e7f7a` | 16,548 | 13,303 | 4,493 | 9,494 | 13,572 | 13,572 | unknown | addr from load 0x7fffee8e7f68 | same | +480 (24%) |
| 10 | `0x7fffee8e7f68` | 16,548 | 15,523 | 3,710 | 11,813 | 13,572 | 13,571 | indirect | idx load 0x7fffee8e7f06 | same | +480 (24%) |

## xz_r  (simpoints: 20105, 2726, 5933)


**Top-10 DCACHE-miss load PCs** — cover 85.0% of 134,509 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62b79` | 90,365 | 38,042 | 516 | 15,510 | 48,299 | 10,600 | stride | +1B | same | +1 (77%) |
| 2 | `0x7ffff3c62acd` | 45,946 | 27,226 | 19,460 | 14,522 | 27,371 | 18,128 | unknown | addr from load 0x7ffff3c63be8 | same | -63 (1%) |
| 3 | `0x7ffff3c62b31` | 30,543 | 18,934 | 13,283 | 11,946 | 18,267 | 13,473 | unknown | addr from load 0x7ffff3c62aa0 | same | -480 (1%) |
| 4 | `0x7ffff3c62afa` | 15,403 | 11,504 | 10,543 | 9,690 | 14,138 | 10,840 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (4%) |
| 5 | `0x7ffff3c63c72` | 4,299 | 4,207 | 2,836 | 2,314 | 3,006 | 2,667 | unknown | addr from load 0x7ffff3c63c67 | same | +8857104 (1%) |
| 6 | `0x7ffff3c63c5a` | 4,299 | 4,113 | 1,096 | 222 | 2,198 | 796 | unknown | addr from load 0x7ffff3c63c29 | same | -95088 (2%) |
| 7 | `0x7ffff7632963` | 35,199 | 3,400 | 163 | 152 | 26,459 | 416 | stride | +1B | same | +1 (100%) |
| 8 | `0x7ffff3c67178` | 15,931 | 2,344 | 11 | 2 | 248 | 54 | unknown | addr from load 0x7ffff3c670df | same | +2 (7%) |
| 9 | `0x7ffff3c63d10` | 14,602 | 2,310 | 15 | 17 | 5,234 | 481 | stride | +1B | same | +1 (71%) |
| 10 | `0x7ffff3c6806a` | 16,545 | 2,304 | 68 | 0 | 2,361 | 112 | constant |  | unknown | +3 (0%), 0 (52%) |

**Top-10 MLC-miss load PCs** — cover 97.9% of 49,988 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62acd` | 45,946 | 27,226 | 19,460 | 14,522 | 27,371 | 18,128 | unknown | addr from load 0x7ffff3c63be8 | same | -63 (1%) |
| 2 | `0x7ffff3c62b31` | 30,543 | 18,934 | 13,283 | 11,946 | 18,267 | 13,473 | unknown | addr from load 0x7ffff3c62aa0 | same | -480 (1%) |
| 3 | `0x7ffff3c62afa` | 15,403 | 11,504 | 10,543 | 9,690 | 14,138 | 10,840 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (4%) |
| 4 | `0x7ffff3c63c72` | 4,299 | 4,207 | 2,836 | 2,314 | 3,006 | 2,667 | unknown | addr from load 0x7ffff3c63c67 | same | +8857104 (1%) |
| 5 | `0x7ffff3c63c5a` | 4,299 | 4,113 | 1,096 | 222 | 2,198 | 796 | unknown | addr from load 0x7ffff3c63c29 | same | -95088 (2%) |
| 6 | `0x7ffff3c68984` | 2,336 | 1,598 | 619 | 28 | 2,089 | 1,471 | stride | -44B | same | -44 (94%) |
| 7 | `0x7ffff3c62b79` | 90,365 | 38,042 | 516 | 15,510 | 48,299 | 10,600 | stride | +1B | same | +1 (77%) |
| 8 | `0x7ffff3c689ba` | 2,336 | 2,143 | 322 | 34 | 2,090 | 1,474 | stride | -44B | same | -44 (94%) |
| 9 | `0x7ffff7632963` | 35,199 | 3,400 | 163 | 152 | 26,459 | 416 | stride | +1B | same | +1 (100%) |
| 10 | `0x7ffff3c63f14` | 2,099 | 1,384 | 118 | 10 | 2,099 | 417 | unknown | addr from load 0x7ffff3c63be8 | same | +1 (4%) |

## xz_r_2  (simpoints: 2443, 28352, 40606)


**Top-10 DCACHE-miss load PCs** — cover 82.8% of 52,561 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62b31` | 46,329 | 13,628 | 1,091 | 702 | 16,493 | 3,460 | unknown | addr from load 0x7ffff3c62aa0 | same | -3232 (1%) |
| 2 | `0x7ffff3c62acd` | 50,419 | 9,367 | 770 | 593 | 4,679 | 1,676 | unknown | addr from load 0x7ffff3c63be8 | same | -404 (1%) |
| 3 | `0x7ffff3c62d1a` | 356,827 | 5,152 | 93 | 731 | 9,269 | 1,052 | stride | +1B | same | +1 (97%) |
| 4 | `0x7ffff3c62b79` | 133,396 | 4,112 | 28 | 786 | 8,757 | 745 | stride | +1B | same | +1 (92%) |
| 5 | `0x7ffff3c62cd6` | 12,146 | 2,655 | 971 | 507 | 4,838 | 1,594 | unknown | addr from load 0x7ffff3c6400f | same | -44 (5%) |
| 6 | `0x7ffff3c681cf` | 50,729 | 2,406 | 3 | 0 | 621 | 43 | stride | -4B | same | -4 (98%) |
| 7 | `0x7ffff3c62d50` | 8,205 | 1,959 | 1,125 | 799 | 4,233 | 1,628 | unknown | ptr-chase | same | -8 (17%) |
| 8 | `0x7ffff3c62cf4` | 4,415 | 1,784 | 1,053 | 739 | 3,871 | 1,533 | unknown | addr from load 0x7ffff3c63fd0 | same | +8 (6%) |
| 9 | `0x7ffff3c62afa` | 4,086 | 1,279 | 676 | 575 | 3,649 | 1,088 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (9%) |
| 10 | `0x7ffff3c63c72` | 1,345 | 1,165 | 331 | 275 | 570 | 561 | unknown | addr from load 0x7ffff3c63c67 | same | -3906876 (1%) |

**Top-10 MLC-miss load PCs** — cover 95.8% of 6,939 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62d50` | 8,205 | 1,959 | 1,125 | 799 | 4,233 | 1,628 | unknown | ptr-chase | same | -8 (17%) |
| 2 | `0x7ffff3c62b31` | 46,329 | 13,628 | 1,091 | 702 | 16,493 | 3,460 | unknown | addr from load 0x7ffff3c62aa0 | same | -3232 (1%) |
| 3 | `0x7ffff3c62cf4` | 4,415 | 1,784 | 1,053 | 739 | 3,871 | 1,533 | unknown | addr from load 0x7ffff3c63fd0 | same | +8 (6%) |
| 4 | `0x7ffff3c62cd6` | 12,146 | 2,655 | 971 | 507 | 4,838 | 1,594 | unknown | addr from load 0x7ffff3c6400f | same | -44 (5%) |
| 5 | `0x7ffff3c62acd` | 50,419 | 9,367 | 770 | 593 | 4,679 | 1,676 | unknown | addr from load 0x7ffff3c63be8 | same | -404 (1%) |
| 6 | `0x7ffff3c62afa` | 4,086 | 1,279 | 676 | 575 | 3,649 | 1,088 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (9%) |
| 7 | `0x7ffff3c63fa9` | 1,162 | 883 | 373 | 253 | 528 | 510 | unknown | addr from load 0x7ffff3c63f90 | same | -4236348 (1%) |
| 8 | `0x7ffff3c63c72` | 1,345 | 1,165 | 331 | 275 | 570 | 561 | unknown | addr from load 0x7ffff3c63c67 | same | -3906876 (1%) |
| 9 | `0x7ffff3c63c5a` | 1,345 | 1,094 | 163 | 97 | 488 | 425 | unknown | addr from load 0x7ffff3c63c29 | same | -93116 (1%) |
| 10 | `0x7ffff3c62d1a` | 356,827 | 5,152 | 93 | 731 | 9,269 | 1,052 | stride | +1B | same | +1 (97%) |

## xz_r_3  (simpoints: 34685, 36264, 51271)


**Top-10 DCACHE-miss load PCs** — cover 82.8% of 60,606 dcache load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62b79` | 123,568 | 13,240 | 153 | 4,306 | 24,109 | 3,287 | stride | +1B | same | +1 (83%) |
| 2 | `0x7ffff3c62acd` | 48,290 | 10,935 | 4,838 | 3,202 | 13,315 | 6,173 | unknown | addr from load 0x7ffff3c63be8 | same | -36 (5%) |
| 3 | `0x7ffff3c62b31` | 31,003 | 9,719 | 4,026 | 2,984 | 12,041 | 5,260 | unknown | addr from load 0x7ffff3c62aa0 | same | -8 (9%) |
| 4 | `0x7ffff3c62afa` | 17,280 | 6,569 | 3,300 | 2,550 | 11,436 | 4,703 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (4%) |
| 5 | `0x7ffff3c63c72` | 3,698 | 2,713 | 1,048 | 757 | 1,374 | 1,282 | unknown | addr from load 0x7ffff3c63c67 | unknown | +6366888 (1%), 0 (10%) |
| 6 | `0x7ffff3c63c5a` | 3,698 | 2,475 | 492 | 221 | 1,039 | 758 | indirect | idx load 0x7ffff3c63c29 | indirect idx load 0x7ffff3c63c29 | -205144 (1%), 0 (11%) |
| 7 | `0x7ffff7632963` | 8,788 | 1,382 | 69 | 17 | 8,788 | 138 | stride | +1B | same | +1 (100%) |
| 8 | `0x7ffff3c67178` | 38,282 | 1,132 | 3 | 0 | 516 | 71 | unknown | addr from load 0x7ffff3c670df | same | +2 (5%) |
| 9 | `0x7ffff3c62d1a` | 57,090 | 1,117 | 16 | 237 | 3,975 | 323 | stride | +1B | stride +1B | +1 (88%), 0 (7%) |
| 10 | `0x7ffff3c62cf4` | 7,960 | 920 | 196 | 123 | 2,054 | 554 | unknown | ptr-chase | same | -8 (43%) |

**Top-10 MLC-miss load PCs** — cover 95.6% of 15,338 mlc load misses

| # | PC | accesses | DC misses | MLC misses | LLC misses | uniq addr | uniq lines | pattern | detail | excl. repeats | top delta (share) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `0x7ffff3c62acd` | 48,290 | 10,935 | 4,838 | 3,202 | 13,315 | 6,173 | unknown | addr from load 0x7ffff3c63be8 | same | -36 (5%) |
| 2 | `0x7ffff3c62b31` | 31,003 | 9,719 | 4,026 | 2,984 | 12,041 | 5,260 | unknown | addr from load 0x7ffff3c62aa0 | same | -8 (9%) |
| 3 | `0x7ffff3c62afa` | 17,280 | 6,569 | 3,300 | 2,550 | 11,436 | 4,703 | unknown | addr from load 0x7ffff3c62aa0 | same | +8 (4%) |
| 4 | `0x7ffff3c63c72` | 3,698 | 2,713 | 1,048 | 757 | 1,374 | 1,282 | unknown | addr from load 0x7ffff3c63c67 | unknown | +6366888 (1%), 0 (10%) |
| 5 | `0x7ffff3c63c5a` | 3,698 | 2,475 | 492 | 221 | 1,039 | 758 | indirect | idx load 0x7ffff3c63c29 | indirect idx load 0x7ffff3c63c29 | -205144 (1%), 0 (11%) |
| 6 | `0x7ffff3c62d50` | 2,707 | 574 | 271 | 127 | 1,918 | 623 | unknown | ptr-chase | same | -8 (12%) |
| 7 | `0x7ffff3c62cd6` | 10,980 | 773 | 233 | 100 | 1,974 | 580 | unknown | addr from load 0x7ffff3c6400f | unknown | +3 (2%), 0 (33%) |
| 8 | `0x7ffff3c62cf4` | 7,960 | 920 | 196 | 123 | 2,054 | 554 | unknown | ptr-chase | same | -8 (43%) |
| 9 | `0x7ffff3c62b79` | 123,568 | 13,240 | 153 | 4,306 | 24,109 | 3,287 | stride | +1B | same | +1 (83%) |
| 10 | `0x7ffff3c63fa9` | 782 | 428 | 112 | 47 | 343 | 337 | unknown | addr from load 0x7ffff3c63f90 | unknown | +6366888 (1%), 0 (28%) |

## Share of all load misses by pattern class (all PCs, not just top-10)

| workload | DC misses | DC constant | DC next_line | DC stride | DC indirect | DC unknown | MLC misses | MLC constant | MLC next_line | MLC stride | MLC indirect | MLC unknown |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| deepsjeng_r | 12,258 | 6% | 0% | 1% | 0% | 93% | 2,666 | 1% | 0% | 0% | 0% | 98% |
| exchange2_r | 0 | 0% | 0% | 0% | 0% | 100% | 0 | 0% | 0% | 0% | 0% | 100% |
| gcc_r | 124,531 | 8% | 15% | 25% | 4% | 48% | 4,447 | 11% | 0% | 19% | 1% | 69% |
| gcc_r_2 | 101,244 | 7% | 15% | 15% | 4% | 59% | 10,335 | 3% | 0% | 5% | 0% | 91% |
| gcc_r_3 | 572,806 | 2% | 2% | 80% | 2% | 15% | 94,545 | 3% | 0% | 86% | 0% | 11% |
| gcc_r_4 | 216,378 | 8% | 8% | 14% | 14% | 56% | 34,901 | 3% | 14% | 21% | 29% | 33% |
| gcc_r_5 | 162,721 | 9% | 15% | 28% | 9% | 39% | 30,559 | 3% | 32% | 19% | 11% | 34% |
| leela_r | 34,719 | 4% | 0% | 53% | 2% | 41% | 137 | 1% | 0% | 10% | 0% | 89% |
| mcf_r | 881,104 | 1% | 0% | 69% | 19% | 10% | 298,489 | 0% | 0% | 88% | 11% | 1% |
| omnetpp_r | 281,833 | 10% | 0% | 2% | 2% | 86% | 89,491 | 5% | 0% | 4% | 2% | 89% |
| perlbench_r | 34,648 | 15% | 0% | 3% | 3% | 79% | 8,648 | 13% | 0% | 1% | 1% | 85% |
| perlbench_r_2 | 90,207 | 13% | 0% | 3% | 1% | 83% | 777 | 0% | 0% | 49% | 13% | 38% |
| perlbench_r_3 | 57,536 | 37% | 0% | 11% | 7% | 44% | 17,937 | 48% | 0% | 19% | 5% | 28% |
| x264_r | 20,867 | 2% | 0% | 96% | 0% | 2% | 2,365 | 0% | 0% | 91% | 0% | 9% |
| x264_r_2 | 31,350 | 3% | 0% | 94% | 0% | 3% | 1,210 | 1% | 0% | 90% | 0% | 10% |
| x264_r_3 | 26,702 | 4% | 0% | 90% | 0% | 7% | 1,628 | 1% | 0% | 82% | 0% | 17% |
| xalancbmk_r | 950,574 | 1% | 0% | 49% | 5% | 45% | 118,549 | 1% | 0% | 5% | 16% | 78% |
| xz_r | 134,509 | 2% | 0% | 41% | 0% | 57% | 49,988 | 0% | 0% | 4% | 0% | 96% |
| xz_r_2 | 52,561 | 1% | 0% | 29% | 1% | 68% | 6,939 | 0% | 1% | 4% | 0% | 95% |
| xz_r_3 | 60,606 | 3% | 0% | 32% | 4% | 62% | 15,338 | 0% | 0% | 3% | 4% | 94% |

## Pattern of the Top-10 PCs (count of PCs per class)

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
