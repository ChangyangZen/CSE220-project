/* Replays one deterministic pseudo-random access stream through the Lab4 prefetchers and
   prints every request-queue call (destination, line, accepted). Compiled once against the
   dirty_11 sources and once against lab4-opt; with default parameters the two logs must be
   identical. See run_equiv.sh. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "prefetcher/pref_ipcp.c"
#include "prefetcher/pref_spp.c"
#include "prefetcher/pref_tmp.c"

void stubs_init(void);
void fq_reset(int cap);
void fq_set_cap(HWP_Type d, int cap);
void fq_drain(void);
extern int fq_log_n[3];
extern Addr fq_log[3][4096];
extern int fq_calls[3];
extern int reg_enabled[4][PREF_TRAIN_LEVEL_NUM];
extern HWP_Type reg_dest[4][PREF_TRAIN_LEVEL_NUM];
void param_set(const char* name, unsigned v);
void param_apply_env(void);

static HWP_Info info_ipcp = {.id = 1}, info_spp = {.id = 2}, info_tmp = {.id = 3};
static HWP hwp_ipcp = {.hwp_info = &info_ipcp}, hwp_spp = {.hwp_info = &info_spp}, hwp_tmp = {.hwp_info = &info_tmp};

static unsigned long long rng = 88172645463325252ull;
static unsigned long long xr(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

int main(int argc, char** argv) {
  long n = argc > 1 ? atol(argv[1]) : 2000000;
  stubs_init();
  fq_reset(12);
  reg_enabled[1][PREF_TRAIN_LEVEL_DCACHE] = 1; reg_dest[1][PREF_TRAIN_LEVEL_DCACHE] = PREF_TO_DCACHE;
  reg_enabled[2][PREF_TRAIN_LEVEL_UMLC] = 1;   reg_dest[2][PREF_TRAIN_LEVEL_UMLC] = PREF_TO_UMLC;
  reg_enabled[3][PREF_TRAIN_LEVEL_DCACHE] = 1; reg_dest[3][PREF_TRAIN_LEVEL_DCACHE] = PREF_TO_DCACHE;
  param_set("IPCP_GS_DEGREE", 16); param_set("IPCP_CS_DEGREE", 8); param_set("IPCP_CPLX_DEGREE", 6);
  param_set("IPCP_OFF_ACC", 15); param_set("IPCP_OFF_CLASSES", 16);
  param_set("SPP_PF_THRESH", 50); param_set("SPP_FILL_THRESH", 50); param_set("TMP_L0_SETS", 512);
  param_apply_env();  // LAB4_PARAMS="NAME=v,NAME=v" for variant runs
  pref_ipcp_init(&hwp_ipcp); pref_spp_init(&hwp_spp); pref_tmp_init(&hwp_tmp);

  /* 16 streams, 16 strided PCs, 8 pointer-chasing PCs over a fixed random successor graph
     spread across >64 regions (so TMP's region table saturates), plus noise. */
  Addr pos[40]; int stride[40];
  for (int i = 0; i < 40; i++) { pos[i] = (xr() & 0xffffffffull) ; stride[i] = (int)(xr() % 13) - 6; if (!stride[i]) stride[i] = 1; }
  enum { G = 20000 };
  static Addr succ[G];
  for (int i = 0; i < G; i++) succ[i] = (xr() % G);
  static Addr gline[G];
  for (int i = 0; i < G; i++) gline[i] = ((xr() % 4096) << 20) | (xr() & 0xfffff);
  int cur[8] = {0};
  unsigned long long h = 1469598103934665603ull;  // FNV over the request log
  long reqs = 0;
  for (long t = 0; t < n; t++) {
    int k = (int)(xr() % 48);
    Addr pc, line;
    if (k < 16) { pc = 0x400000 + 0x40 * k; line = pos[k] + (xr() % 8 == 0 ? 2 : 1); pos[k] = line; }
    else if (k < 32) { pc = 0x500000 + 0x40 * k; line = pos[k] + stride[k]; pos[k] = line; }
    else if (k < 40) { int c = k - 32; pc = 0x600000 + 0x40 * c; cur[c] = (int)succ[cur[c] + c < G ? cur[c] : 0]; if (xr() % 50 == 0) cur[c] = (int)(xr() % G); line = gline[cur[c]]; }
    else { pc = 0x700000 + 0x40 * (xr() % 64); line = xr() & 0xfffffffffull; }
    if (xr() % 16 == 0) { pos[k % 40] = xr() & 0xffffffffull; }  // jumps
    Addr a = line << 6;
    unsigned r = (unsigned)(xr() % 10);
    if (r < 5) { pref_ipcp_dl0_miss(a, pc); pref_tmp_dl0_miss(a, pc); if (r < 2) pref_spp_umlc_miss(0, a, pc, 0); else pref_spp_umlc_hit(0, a, pc, 0); }
    else if (r < 8) { pref_ipcp_dl0_hit(a, pc); }
    else { pref_ipcp_dl0_pref_hit(a, pc); pref_tmp_dl0_pref_hit(a, pc); pref_spp_umlc_pref_hit(0, a, pc, 0); }
    for (int d = 0; d < 3; d++) {
      for (int i = 0; i < fq_log_n[d]; i++) { h = (h ^ (fq_log[d][i] * 3 + (unsigned)d)) * 1099511628211ull; reqs++; }
      fq_log_n[d] = 0;
    }
    h = (h ^ (unsigned long long)(fq_calls[0] + 7 * fq_calls[1] + 31 * fq_calls[2])) * 1099511628211ull;
    if (xr() % 3 == 0) fq_drain();  // the queue drains at its own pace: rejections happen
  }
  printf("requests %ld  calls %d/%d/%d  hash %016llx\n", reqs, fq_calls[0], fq_calls[1], fq_calls[2], h);
  return 0;
}
