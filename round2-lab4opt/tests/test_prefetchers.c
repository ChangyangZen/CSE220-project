/* Deterministic unit tests for the lab4-opt prefetcher fixes and variants.
 *
 * The three prefetcher sources are compiled into this translation unit so the tests can
 * drive and inspect their internal (static) state. Each case runs in its own forked
 * process, once with the incumbent behaviour (fix flags 0) and once with the fix, and
 * states what each mode must do. Build and run: ./run_tests.sh
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../scarab/src/prefetcher/pref_ipcp.c"
#include "../../scarab/src/prefetcher/pref_spp.c"
#include "../../scarab/src/prefetcher/pref_tmp.c"

void stubs_init(void);
Counter stat(Stat_Enum s);
void fq_reset(int cap);
void fq_set_cap(HWP_Type d, int cap);
void fq_drain(void);
int fq_logged(HWP_Type d, Addr line);
extern int fq_calls[3];
extern int fq_log_n[3];
extern Addr fq_log[3][4096];
extern int reg_enabled[4][PREF_TRAIN_LEVEL_NUM];
extern HWP_Type reg_dest[4][PREF_TRAIN_LEVEL_NUM];
void param_set(const char* name, unsigned v);

static int failures;
#define CHECK(cond, ...)                                    \
  do {                                                      \
    if (!(cond)) {                                          \
      failures++;                                           \
      printf("    FAIL %s:%d: ", __FILE__, __LINE__);       \
      printf(__VA_ARGS__);                                  \
      printf("\n");                                         \
    }                                                       \
  } while (0)

static HWP_Info info_ipcp = {.id = 1}, info_spp = {.id = 2}, info_tmp = {.id = 3};
static HWP hwp_ipcp = {.hwp_info = &info_ipcp}, hwp_spp = {.hwp_info = &info_spp}, hwp_tmp = {.hwp_info = &info_tmp};

/* Golden-Cove-like final configuration: IPCP + TMP at DCACHE (dest DCACHE), SPP at MLC. */
static void setup(void) {
  stubs_init();
  fq_reset(1000);
  reg_enabled[1][PREF_TRAIN_LEVEL_DCACHE] = 1;
  reg_dest[1][PREF_TRAIN_LEVEL_DCACHE] = PREF_TO_DCACHE;
  reg_enabled[2][PREF_TRAIN_LEVEL_UMLC] = 1;
  reg_dest[2][PREF_TRAIN_LEVEL_UMLC] = PREF_TO_UMLC;
  reg_enabled[3][PREF_TRAIN_LEVEL_DCACHE] = 1;
  reg_dest[3][PREF_TRAIN_LEVEL_DCACHE] = PREF_TO_DCACHE;
  param_set("IPCP_GS_DEGREE", 16);
  param_set("IPCP_CS_DEGREE", 8);
  param_set("IPCP_CPLX_DEGREE", 6);
  param_set("IPCP_OFF_ACC", 15);
  param_set("IPCP_OFF_CLASSES", 16);
  param_set("SPP_PF_THRESH", 50);
  param_set("SPP_FILL_THRESH", 50);
  param_set("TMP_L0_SETS", 4096);
}

static void init_all(void) {
  pref_ipcp_init(&hwp_ipcp);
  pref_spp_init(&hwp_spp);
  pref_tmp_init(&hwp_tmp);
}

/* =============================== IPCP ================================= */

/* A queue rejection must not leave a filter entry that suppresses the retry. */
static void t_ipcp_reject_retry(int fix) {
  param_set("IPCP_FIX_RR", fix);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr L = 0x123400;
  fq_set_cap(PREF_TO_DCACHE, 0);  // full queue
  ipcp_issue(p, L, L + 5, IPCP_CS, FALSE);
  CHECK(stat(IPCP_Q_REJECT) == 1, "rejection counted");
  fq_set_cap(PREF_TO_DCACHE, 100);
  int calls = fq_calls[PREF_TO_DCACHE];
  ipcp_issue(p, L, L + 5, IPCP_CS, FALSE);
  if (fix) {
    CHECK(fq_calls[PREF_TO_DCACHE] == calls + 1 && fq_logged(PREF_TO_DCACHE, L + 5), "retry reaches the queue");
    CHECK(stat(IPCP_RR_SUPPRESS_REJ) == 0, "no suppression");
  } else {
    CHECK(fq_calls[PREF_TO_DCACHE] == calls && !fq_logged(PREF_TO_DCACHE, L + 5), "incumbent suppresses the retry");
    CHECK(stat(IPCP_RR_SUPPRESS_REJ) == 1, "suppression counted");
  }
}

/* A shadow (switched-off class) candidate must not suppress a later real request. */
static void t_ipcp_shadow_then_real(int fix) {
  param_set("IPCP_FIX_RR", fix);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr L = 0x200000;
  p->degree_scale[IPCP_NL] = 0;  // NL switched off: shadow only
  ipcp_issue(p, L, L + 1, IPCP_NL, FALSE);
  CHECK(fq_calls[PREF_TO_DCACHE] == 0, "shadow never reaches the queue");
  CHECK(stat(IPCP_SHADOW_ISSUE) == 1, "shadow tracked");
  ipcp_issue(p, L, L + 1, IPCP_CS, FALSE);  // real candidate, same line and level
  if (fix) {
    CHECK(fq_logged(PREF_TO_DCACHE, L + 1), "real request sent after shadow");
  } else {
    CHECK(!fq_logged(PREF_TO_DCACHE, L + 1), "incumbent: shadow suppresses the real request");
    CHECK(stat(IPCP_RR_SUPPRESS_SHADOW) == 1, "counted");
  }
  /* shadow feedback still deduplicated: a repeat shadow candidate is not double counted */
  uns before = (uns)p->issued[IPCP_NL];
  ipcp_issue(p, L, L + 1, IPCP_NL, FALSE);
  CHECK(p->issued[IPCP_NL] == before, "repeat shadow candidate not re-counted (issued %u -> %u)", before,
        (uns)p->issued[IPCP_NL]);
}

/* Actual duplicates are still filtered; the level bit keeps L1D and MLC requests apart. */
static void t_ipcp_duplicates(int fix) {
  param_set("IPCP_FIX_RR", fix);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr L = 0x300000;
  ipcp_issue(p, L, L + 7, IPCP_CS, FALSE);
  fq_drain();  // request left the queue
  int calls = fq_calls[PREF_TO_DCACHE];
  ipcp_issue(p, L, L + 7, IPCP_CS, FALSE);
  CHECK(fq_calls[PREF_TO_DCACHE] == calls, "duplicate filtered before the queue");
  CHECK(stat(IPCP_RR_FILTER) == 1, "filter hit counted");
  /* a matched (still queued) request commits the filter as well */
  ipcp_issue(p, L, L + 9, IPCP_CS, FALSE);
  ipcp_issue(p, L, L + 11, IPCP_CS, FALSE);
  CHECK(stat(IPCP_Q_MATCH) == 0, "no match yet");
  /* an MLC-level request for the same line is a different filter entry */
  ipcp_issue(p, L, L + 7, IPCP_CS, TRUE);
  CHECK(fq_logged(PREF_TO_UMLC, L + 7), "MLC request for an L1D-requested line still sent");
  /* queue match path */
  fq_reset(100);
  ipcp_issue(p, L, L + 100, IPCP_CS, FALSE);
  p->rr[rr_idx(L + 100, FALSE)] = 0;  // forget it in the filter, keep it queued
  ipcp_issue(p, L, L + 100, IPCP_CS, FALSE);
  CHECK(stat(IPCP_Q_MATCH) == 1, "queue match counted");
  CHECK(p->rr[rr_idx(L + 100, FALSE)] == rr_tag(L + 100, FALSE), "match commits the filter entry");
}

/* Make a 2KB region dense (24 of 32 lines touched), from the region's own start. */
static void touch_region(Ipcp* p, Addr region, int n) {
  for (int i = 0; i < n; i++)
    rst_update(p, region * 32 + (Addr)i);
}

/* A dense neighbour that is also the replacement victim must still give its direction. */
static void t_ipcp_dir(int fix) {
  param_set("IPCP_FIX_DIR", fix);
  param_set("IPCP_RST_N", 2);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr R = 0x5000;
  /* lower neighbour R-1 dense, then an unrelated region so R-1 becomes LRU */
  touch_region(p, R - 1, 24);
  rst_update(p, 0x9999 * 32);
  Ipcp_Rst* r = rst_update(p, R * 32 + 3);
  CHECK(r->dense, "density inherited");
  CHECK(stat(IPCP_DIR_VICTIM) == 1, "victim-neighbour case counted");
  if (fix)
    CHECK(r->dir == 4, "lower dense neighbour -> ascending (+4), got %d", r->dir);
  else
    CHECK(r->dir == -4, "incumbent reads the cleared victim as the upper neighbour: got %d", r->dir);

  /* upper neighbour R+1+16 victimised: descending in both modes */
  Addr U = 0x7000;
  touch_region(p, U + 1, 24);
  rst_update(p, 0x8888 * 32);
  r = rst_update(p, U * 32 + 3);
  CHECK(r->dir == -4, "upper dense neighbour -> descending, got %d", r->dir);
}

/* Lead: target = line + stride*(lead+k), k = 1..degree. */
static void prime_cs(Ipcp* p, Addr pc, Addr line, int stride) {
  Ipcp_Ip* e = &p->ip[ipcp_ip_idx(pc)];
  memset(e, 0, sizeof(*e));
  e->valid = TRUE;
  e->tag = ipcp_ip_tag(pc);
  e->stride = stride;
  e->conf = 3;
  e->last_line = (line - stride) & N_BIT_MASK(IPCP_LAST_BITS);
}

static void t_ipcp_lead(int lead) {
  param_set("IPCP_CS_LEAD", lead);
  param_set("IPCP_GS_LEAD", lead);
  param_set("IPCP_CS_DEGREE", 8);
  param_set("IPCP_GS_ON", 0);  // isolate constant stride first
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr pc = 0x401000, line = 0x40000;
  prime_cs(p, pc, line, 1);
  ipcp_train(p, line << 6, pc, FALSE);
  CHECK(fq_log_n[PREF_TO_DCACHE] == 8, "at most degree candidates (%d)", fq_log_n[PREF_TO_DCACHE]);
  for (int k = 1; k <= 8; k++)
    CHECK(fq_logged(PREF_TO_DCACHE, line + lead + k), "lead %d: +%d requested", lead, lead + k);
  for (int k = 1; k <= lead; k++)
    CHECK(!fq_logged(PREF_TO_DCACHE, line + k), "lead %d: nearest +%d skipped (stream startup)", lead, k);
  /* negative stride */
  fq_reset(1000);
  Addr pc2 = 0x402340, l2 = 0x90000;
  prime_cs(p, pc2, l2, -3);
  ipcp_train(p, l2 << 6, pc2, FALSE);
  for (int k = 1; k <= 8; k++)
    CHECK(fq_logged(PREF_TO_DCACHE, l2 - 3 * (Addr)(lead + k)), "lead %d: stride -3, k=%d", lead, k);
  /* reversal: the stride flips sign. Hysteresis keeps the old stride for one access (conf 3->2),
     so any request still follows the old direction from the new line; a second reversed
     access drops conf below 2 and stops constant-stride requests. */
  fq_reset(1000);
  Addr l2r = l2 + 3;
  ipcp_train(p, l2r << 6, pc2, FALSE);
  for (int i = 0; i < fq_log_n[PREF_TO_DCACHE]; i++) {
    Addr x = fq_log[PREF_TO_DCACHE][i];
    CHECK(x < l2r && (l2r - x) % 3 == 0 && (l2r - x) / 3 > (Addr)lead, "reversal: %llx follows old stride past the lead",
          (unsigned long long)x);
  }
  Counter cs_before = stat(IPCP_ISSUE_CS);
  ipcp_train(p, (l2r + 3) << 6, pc2, FALSE);
  CHECK(stat(IPCP_ISSUE_CS) == cs_before, "second reversed access: no constant-stride requests");
  /* page boundary with cross-page off: only same-page candidates survive */
  param_set("IPCP_CROSS_PAGE", 0);
  fq_reset(1000);
  Addr pc3 = 0x403000, l3 = 0x80000 + 60;  // 4 lines before the page end
  prime_cs(p, pc3, l3, 1);
  ipcp_train(p, l3 << 6, pc3, FALSE);
  int expect = 0;
  for (int k = 1; k <= 8; k++)
    if (((l3 + lead + k) >> 6) == (l3 >> 6))
      expect++;
  CHECK(fq_log_n[PREF_TO_DCACHE] == expect, "lead %d: %d same-page requests, got %d", lead, expect,
        fq_log_n[PREF_TO_DCACHE]);
}

static void t_ipcp_lead_stream(int lead) {
  param_set("IPCP_GS_LEAD", lead);
  param_set("IPCP_GS_DEGREE", 8);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  for (int desc = 0; desc < 2; desc++) {
    Addr pc = desc ? 0x404800 : 0x404000;
    Addr region = desc ? 0x6000 : 0x3000;
    for (int i = 0; i < 26; i++)  // dense stream, ascending or descending within the region
      ipcp_train(p, (region * 32 + (Addr)(desc ? 31 - i : i)) << 6, pc, FALSE);
    fq_reset(1000);
    memset(p->rr, 0, IPCP_RR_N * sizeof(Addr));
    Addr line = region * 32 + (desc ? 5 : 26);
    ipcp_train(p, line << 6, pc, FALSE);
    CHECK(fq_log_n[PREF_TO_DCACHE] == 8, "stream desc=%d: degree 8 candidates, got %d", desc, fq_log_n[PREF_TO_DCACHE]);
    for (int k = 1; k <= 8; k++) {
      Addr want = desc ? line - (Addr)(lead + k) : line + (Addr)(lead + k);
      CHECK(fq_logged(PREF_TO_DCACHE, want), "stream desc=%d lead %d: k=%d", desc, lead, k);
    }
  }
}

/* Controller: late-heavy usefulness raises the lead, rejections lower it. */
static void t_ipcp_lead_ctrl(int unused) {
  (void)unused;
  param_set("IPCP_LEAD_CTRL", 1);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  CHECK(ipcp_lead(p, IPCP_GS) == 0, "starts at lead 0");
  for (int w = 0; w < 2; w++) {
    p->lead[IPCP_GS].late = 120;  // 47% of attempts useful, 100% late
    for (int i = 0; i < 256; i++)
      ipcp_lead_attempt(p, IPCP_GS, FALSE);
  }
  CHECK(ipcp_lead(p, IPCP_GS) == 4, "two late-heavy windows: lead 4, got %u", ipcp_lead(p, IPCP_GS));
  CHECK(ipcp_lead(p, IPCP_CS) == 0, "classes independent");
  p->lead[IPCP_GS].late = 120;
  for (int i = 0; i < 256; i++)
    ipcp_lead_attempt(p, IPCP_GS, i < 80);  // 31% rejected
  CHECK(ipcp_lead(p, IPCP_GS) == 2, "rejections lower the lead, got %u", ipcp_lead(p, IPCP_GS));
  p->lead[IPCP_GS].timely = 120;  // useful but timely: hold
  for (int i = 0; i < 256; i++)
    ipcp_lead_attempt(p, IPCP_GS, FALSE);
  CHECK(ipcp_lead(p, IPCP_GS) == 2, "timely window holds, got %u", ipcp_lead(p, IPCP_GS));
  for (int i = 0; i < 256; i++)  // no usefulness at all
    ipcp_lead_attempt(p, IPCP_GS, FALSE);
  CHECK(ipcp_lead(p, IPCP_GS) == 0, "useless window lowers, got %u", ipcp_lead(p, IPCP_GS));
  /* trk_use from a miss feeds `late`, from a prefetch hit feeds `timely` */
  trk_insert(p, 0x1000, IPCP_CS, FALSE);
  trk_use(p, 0x1000, TRUE);
  trk_insert(p, 0x2000, IPCP_CS, FALSE);
  trk_use(p, 0x2000, FALSE);
  CHECK(p->lead[IPCP_CS].late == 1 && p->lead[IPCP_CS].timely == 1, "tracker feeds the controller");
  for (Addr l = 0x10000; l < 0x10000 + 600; l++) {  // 9-bit counters saturate
    trk_insert(p, l, IPCP_CS, FALSE);
    trk_use(p, l, TRUE);
  }
  CHECK(p->lead[IPCP_CS].late == 511, "late counter saturates at 511, got %u", p->lead[IPCP_CS].late);
}

/* tmp_skip_mode 2 signal: only a real stream/stride request on this trigger counts. */
static void t_ipcp_trigger_covered(int unused) {
  (void)unused;
  param_set("IPCP_FIX_RR", 1);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr pc = 0x405000, line = 0x70000;
  prime_cs(p, pc, line, 2);
  ipcp_train(p, line << 6, pc, TRUE);
  CHECK(pref_ipcp_trigger_covered(line << 6, pc), "confident stride with requests: covered");
  CHECK(!pref_ipcp_trigger_covered((line + 1) << 6, pc), "other trigger line: not covered");
  /* class switched off: shadow only */
  p->degree_scale[IPCP_CS] = 0;
  prime_cs(p, pc, line + 100, 2);
  ipcp_train(p, (line + 100) << 6, pc, TRUE);
  CHECK(!pref_ipcp_trigger_covered((line + 100) << 6, pc), "shadow-only prediction: not covered");
  /* all rejected */
  p->degree_scale[IPCP_CS] = 4;
  fq_set_cap(PREF_TO_DCACHE, 0);
  fq_drain();
  prime_cs(p, pc, line + 300, 2);
  ipcp_train(p, (line + 300) << 6, pc, TRUE);
  CHECK(!pref_ipcp_trigger_covered((line + 300) << 6, pc), "all candidates rejected: not covered");
  /* unknown PC: IP entry allocation, NL only */
  fq_set_cap(PREF_TO_DCACHE, 100);
  ipcp_train(p, (line + 500) << 6, 0x777000, TRUE);
  CHECK(!pref_ipcp_trigger_covered((line + 500) << 6, 0x777000), "new PC: not covered");
}

/* Clearing stale stream evidence after an out-of-range jump. */
static void t_ipcp_clear_stream(int fix) {
  param_set("IPCP_CLEAR_STREAM_JUMP", fix);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr pc = 0x406000, region = 0x4000;
  for (int i = 0; i < 26; i++)
    ipcp_train(p, (region * 32 + (Addr)i) << 6, pc, FALSE);
  CHECK(pref_ipcp_pc_covered(pc), "stream PC covered");
  ipcp_train(p, (region * 32 + 5000) << 6, pc, TRUE);  // jump beyond the 7-bit stride
  Ipcp_Ip* e = &p->ip[ipcp_ip_idx(pc)];
  CHECK(e->stream == !fix, "after the jump: stream bit %d", e->stream);
  ipcp_train(p, (region * 32 + 9000) << 6, pc, TRUE);  // second jump: confidence below 2
  CHECK(pref_ipcp_pc_covered(pc) == !fix, "after two jumps: covered=%d", pref_ipcp_pc_covered(pc));
}

/* =============================== SPP ================================== */

static void t_spp_reject_retry(int fix) {
  param_set("SPP_FIX_FILTER", fix);
  init_all();
  Spp* p = &spp_mlc[0];
  Addr line = 0x55500;
  fq_set_cap(PREF_TO_UMLC, 0);
  spp_issue(p, line, TRUE);
  CHECK(stat(SPP_Q_REJECT) == 1, "rejection counted");
  Counter useful0 = p->pf_useful;
  spp_filter_demand(p, line);  // demand access to the rejected candidate
  if (fix) {
    CHECK(p->pf_useful == useful0, "no useful credit for an unsent prefetch");
  } else {
    CHECK(p->pf_useful == useful0 + 1 && stat(SPP_REJECT_CREDIT) == 1, "incumbent credits the rejected candidate");
  }
  fq_set_cap(PREF_TO_UMLC, 100);
  int calls = fq_calls[PREF_TO_UMLC];
  spp_issue(p, line, TRUE);
  if (fix)
    CHECK(fq_calls[PREF_TO_UMLC] == calls + 1 && fq_logged(PREF_TO_UMLC, line), "retry reaches the queue");
  else
    CHECK(fq_calls[PREF_TO_UMLC] == calls && stat(SPP_FILTER_STALE) == 1, "incumbent filters the retry");
  /* accepted request: duplicates still filtered; then credit works */
  fq_drain();
  calls = fq_calls[PREF_TO_UMLC];
  spp_issue(p, line + 1, TRUE);
  spp_issue(p, line + 1, TRUE);
  CHECK(fq_calls[PREF_TO_UMLC] == calls + 1, "duplicate filtered");
  Counter u = p->pf_useful;
  spp_filter_demand(p, line + 1);
  CHECK(p->pf_useful == u + 1, "accepted request earns credit");
}

/* =============================== TMP ================================== */

static int tmp_refs_consistent(Tmp* p, int check_targets) {
  uns count[TMP_RT_N] = {0};
  size_t n = (size_t)p->sets * TMP_WAYS;
  int bad_tgt = 0;
  for (size_t i = 0; i < n; i++)
    if (p->meta[i].valid) {
      count[p->meta[i].rt_idx]++;
      if (check_targets && tmp_target(p, &p->meta[i]) != p->diag_tgt[i])
        bad_tgt++;
    }
  for (uns s = 0; s < TMP_RT_N; s++)
    if (count[s] != p->rt[s].ref) {
      printf("    slot %u: ref %u, counted %u\n", s, p->rt[s].ref, count[s]);
      return 0;
    }
  if (bad_tgt)
    printf("    %d stale decoded successors\n", bad_tgt);
  return bad_tgt == 0;
}

static Addr region_line(uns r, uns off) {
  return ((Addr)(r + 1) << TMP_LO_BITS) | off;
}

/* Dictionary saturation, overwrite and eviction. */
static void t_tmp_regions(int fix) {
  param_set("TMP_FIX_RT", fix);
  param_set("TMP_L0_SETS", 256);
  init_all();
  Tmp* p = &tmp_l0[0];
  /* 64 correlations, one per region: fills every slot */
  for (uns r = 0; r < TMP_RT_N; r++)
    tmp_record(p, 0x1000 + r, region_line(r, r), 0);
  CHECK(tmp_refs_consistent(p, 1), "64 regions: consistent");
  /* 65th region */
  tmp_record(p, 0x1000 + 64, region_line(64, 7), 0);
  if (fix) {
    CHECK(stat(TMP_TRAIN_SKIP) == 1, "saturated: training skipped");
    CHECK(tmp_lookup(p, 0x1000 + 64, 0) == NULL, "new correlation not inserted");
    CHECK(tmp_refs_consistent(p, 1), "no stale successor");
  } else {
    CHECK(stat(TMP_RT_STALE) == 1 && stat(TMP_RT_STALE_REFS) == 1, "incumbent recycles a live slot");
    CHECK(!tmp_refs_consistent(p, 1), "incumbent: a live correlation now decodes wrongly");
    Tmp_Ent* e0 = tmp_lookup(p, 0x1000, 0);
    CHECK(e0 && tmp_target(p, e0) != region_line(0, 0), "old successor changed silently");
  }
  /* overwrite: retarget a conf-1 correlation to a new region; its own slot is released */
  Tmp_Ent* e5 = tmp_lookup(p, 0x1000 + 5, 0);
  CHECK(e5 != NULL, "entry present");
  tmp_record(p, 0x1000 + 5, region_line(70, 9), 0);
  e5 = tmp_lookup(p, 0x1000 + 5, 0);
  if (fix) {
    CHECK(e5 && tmp_target(p, e5) == region_line(70, 9), "retarget reuses the released slot");
    CHECK(tmp_refs_consistent(p, 1), "consistent after overwrite");
  }
  /* raise a correlation's confidence, then present a different successor: conf drops, no change */
  tmp_record(p, 0x1000 + 6, region_line(6, 6), 0);
  Tmp_Ent* e6 = tmp_lookup(p, 0x1000 + 6, 0);
  CHECK(e6 && e6->conf == 2, "conf 2");
  uns refs_before = p->rt[e6->rt_idx].ref;
  tmp_record(p, 0x1000 + 6, region_line(90, 1), 0);
  CHECK(e6->conf == 1 && p->rt[e6->rt_idx].ref == refs_before, "decrement leaves references alone");
  /* eviction: 13 triggers in one set (12 ways) */
  uns set0 = tmp_set(p, 0x200000, 0);
  Addr from[13];
  int nf = 0;
  for (Addr a = 0x200000; nf < 13; a++)
    if (tmp_set(p, a, 0) == set0 && tmp_lookup(p, a, 0) == NULL) {
      int dup = 0;
      for (int j = 0; j < nf; j++)
        dup |= tmp_tag(from[j], 0) == tmp_tag(a, 0);
      if (!dup)
        from[nf++] = a;
    }
  for (int i = 0; i < 13; i++)  // all to region 6 (already resident)
    tmp_record(p, from[i], region_line(6, (uns)i), 0);
  CHECK(tmp_refs_consistent(p, fix), "consistent after eviction (fix=%d)", fix);
  if (fix) {
    /* every slot referenced; evicting a victim whose slot it alone holds frees that slot */
    uns s12 = tmp_lookup(p, from[12], 0)->rt_idx;
    (void)s12;
    CHECK(tmp_refs_consistent(p, 1), "decoded successors all correct");
  }
}

/* Confidence by depth, promotion depth and PC context. */
static void t_tmp_chain(int unused) {
  (void)unused;
  param_set("TMP_FIX_RT", 1);
  param_set("TMP_L0_DEEP_CONF", 2);
  param_set("TMP_PROMOTE_DEPTH", 1);
  param_set("TMP_L0_DEGREE", 3);
  init_all();
  Tmp* p = &tmp_l0[0];
  Addr A = 0x10000, B = 0x23456, C = 0x34567, D = 0x45678;
  tmp_record(p, A, B, 0);
  tmp_record(p, B, C, 0);
  tmp_record(p, C, D, 0);
  tmp_prefetch(p, A, 0);
  CHECK(fq_logged(PREF_TO_DCACHE, B) && !fq_logged(PREF_TO_DCACHE, C), "depth 1 at conf 1 only");
  CHECK(stat(TMP_ISSUE_D1) == 1 && stat(TMP_ISSUE_D2) == 0, "per-depth counts");
  tmp_record(p, B, C, 0);  // B->C conf 2
  tmp_lookup(p, B, 0)->rrpv = 2;
  fq_reset(1000);
  tmp_prefetch(p, A, 0);
  CHECK(fq_logged(PREF_TO_DCACHE, C) && !fq_logged(PREF_TO_DCACHE, D), "conf-2 second link followed, conf-1 third not");
  CHECK(tmp_lookup(p, A, 0)->rrpv == 0, "first link promoted");
  CHECK(tmp_lookup(p, B, 0)->rrpv == 2, "deeper speculative link not promoted");
}

static void t_tmp_pc_ctx(int unused) {
  (void)unused;
  param_set("TMP_PC_CTX", 1);
  param_set("TMP_FIX_RT", 1);
  init_all();
  Tmp* p = &tmp_l0[0];
  Addr pc1 = 0x401234, pc2 = 0x4ff678;
  Addr A = 0x10000, B1 = 0x20000, B2 = 0x30000;
  /* the same source line has different successors under two PCs */
  tmp_record(p, A, B1, tmp_ctx(pc1));
  tmp_record(p, A, B2, tmp_ctx(pc2));
  Tmp_Ent* e1 = tmp_lookup(p, A, tmp_ctx(pc1));
  Tmp_Ent* e2 = tmp_lookup(p, A, tmp_ctx(pc2));
  CHECK(e1 && e2 && e1 != e2, "separate entries per PC context");
  CHECK(e1 && tmp_target(p, e1) == B1 && e2 && tmp_target(p, e2) == B2, "each PC keeps its successor");
  /* via training: consecutive misses of one PC */
  fq_reset(1000);
  tmp_train(p, A << 6, pc1, TRUE);
  CHECK(fq_logged(PREF_TO_DCACHE, B1) && !fq_logged(PREF_TO_DCACHE, B2), "trigger PC selects its successor");
}

/* tmp_skip_mode dispatch. */
static void t_tmp_skip_mode(int mode) {
  param_set("TMP_SKIP_MODE", mode);
  param_set("IPCP_FIX_RR", 1);
  init_all();
  Ipcp* p = &ipcp_l0[0];
  Addr pc = 0x407000, line = 0x60000;
  prime_cs(p, pc, line, 2);
  /* IPCP first (callback order), then TMP */
  pref_ipcp_dl0_miss(line << 6, pc);
  pref_tmp_dl0_miss(line << 6, pc);
  CHECK(stat(TMP_SKIP_TRIG) == (mode != 0), "mode %d: stride trigger skipped=%llu", mode, stat(TMP_SKIP_TRIG));
  /* stride class switched off: mode 1 still skips (IP entry confident), mode 2 does not */
  p->degree_scale[IPCP_CS] = 0;
  Counter s0 = stat(TMP_SKIP_TRIG);
  prime_cs(p, pc, line + 200, 2);
  pref_ipcp_dl0_miss((line + 200) << 6, pc);
  pref_tmp_dl0_miss((line + 200) << 6, pc);
  CHECK(stat(TMP_SKIP_TRIG) - s0 == (mode == 1), "mode %d: shadow-only trigger skipped=%llu", mode,
        stat(TMP_SKIP_TRIG) - s0);
}

/* ============================ runner ================================== */

typedef struct {
  const char* name;
  void (*fn)(int);
  int arg;
} Case;

static const Case cases[] = {
    {"ipcp_reject_retry/incumbent", t_ipcp_reject_retry, 0},
    {"ipcp_reject_retry/fixed", t_ipcp_reject_retry, 1},
    {"ipcp_shadow_then_real/incumbent", t_ipcp_shadow_then_real, 0},
    {"ipcp_shadow_then_real/fixed", t_ipcp_shadow_then_real, 1},
    {"ipcp_duplicates/incumbent", t_ipcp_duplicates, 0},
    {"ipcp_duplicates/fixed", t_ipcp_duplicates, 1},
    {"ipcp_dir/incumbent", t_ipcp_dir, 0},
    {"ipcp_dir/fixed", t_ipcp_dir, 1},
    {"ipcp_lead/0", t_ipcp_lead, 0},
    {"ipcp_lead/2", t_ipcp_lead, 2},
    {"ipcp_lead/4", t_ipcp_lead, 4},
    {"ipcp_lead_stream/0", t_ipcp_lead_stream, 0},
    {"ipcp_lead_stream/2", t_ipcp_lead_stream, 2},
    {"ipcp_lead_stream/4", t_ipcp_lead_stream, 4},
    {"ipcp_lead_ctrl", t_ipcp_lead_ctrl, 0},
    {"ipcp_trigger_covered", t_ipcp_trigger_covered, 0},
    {"ipcp_clear_stream/incumbent", t_ipcp_clear_stream, 0},
    {"ipcp_clear_stream/fixed", t_ipcp_clear_stream, 1},
    {"spp_reject_retry/incumbent", t_spp_reject_retry, 0},
    {"spp_reject_retry/fixed", t_spp_reject_retry, 1},
    {"tmp_regions/incumbent", t_tmp_regions, 0},
    {"tmp_regions/fixed", t_tmp_regions, 1},
    {"tmp_chain", t_tmp_chain, 0},
    {"tmp_pc_ctx", t_tmp_pc_ctx, 0},
    {"tmp_skip_mode/0", t_tmp_skip_mode, 0},
    {"tmp_skip_mode/1", t_tmp_skip_mode, 1},
    {"tmp_skip_mode/2", t_tmp_skip_mode, 2},
};

int main(int argc, char** argv) {
  int failed = 0, n = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    if (argc > 1 && !strstr(cases[i].name, argv[1]))
      continue;
    n++;
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
      setup();
      cases[i].fn(cases[i].arg);
      exit(failures ? 1 : 0);
    }
    int st;
    waitpid(pid, &st, 0);
    int ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
    printf("%s %s\n", ok ? "PASS" : "FAIL", cases[i].name);
    failed += !ok;
  }
  printf("%d/%d passed\n", n - failed, n);
  return failed != 0;
}
