/***************************************************************************************
 * File         : prefetcher/pref_spp.c
 * Description  : Lab4 SPP-style MLC prefetcher (after Kim et al., "Path Confidence based
 *                Lookahead Prefetching", MICRO 2016). Learns per-4KB-page delta
 *                signatures, predicts the next delta from a signature-indexed pattern
 *                table and walks ahead while the path confidence stays above a
 *                threshold. High-confidence prefetches fill the MLC, the rest the LLC.
 *                Prefetches never leave the trigger's 4KB page (the MLC sees physical
 *                addresses); a small global history table seeds signatures for pages
 *                entered by a stream crossing a page boundary.
 *
 * Hardware budget (defaults). The simulated tables store and compare exactly these widths
 * (partial tags alias like hardware; prefetch addresses come from the trigger access):
 *   ST  : 256 x (valid 1 + page tag 16 + last offset 6 + sig 12 + lru 8) = 256 x 43 b = 1376 B
 *   PT  : 512 x (c_sig 4 + 4 x (delta 7 + c_delta 4))                   = 512 x 48 b = 3072 B
 *   PF filter: 1024 x (tag 10 + valid 1 + useful 1)                   = 1024 x 12 b = 1536 B
 *   GHR : 8 x (valid 1 + sig 12 + conf 7 + last offset 6 + delta 7)   =   8 x 33 b =   33 B
 *   accuracy counters 2 x 10 b                                                     =    3 B
 *   total 6020 B (5.9 KB) per instance.
 * lab4-opt: spp_fix_filter installs a filter entry only after the queue accepts or matches
 * the request (no new state). filter_why[] and the SPP_* diagnostics are evaluation-only.
 ***************************************************************************************/

#include <string.h>

#include "globals/assert.h"
#include "globals/global_defs.h"
#include "globals/global_types.h"
#include "globals/global_vars.h"
#include "globals/utils.h"

#include "debug/debug.param.h"
#include "debug/debug_macros.h"
#include "debug/debug_print.h"

#include "core.param.h"
#include "general.param.h"
#include "memory/memory.param.h"
#include "prefetcher/pref.param.h"
#include "prefetcher/pref_common.h"
#include "prefetcher/pref_lab4.param.h"
#include "prefetcher/pref_spp.h"
#include "statistics.h"

#define SPP_SIG_BITS 12
#define SPP_SIG_MASK ((1u << SPP_SIG_BITS) - 1)
#define SPP_SIG_SHIFT 3
#define SPP_DELTA_N 4
#define SPP_CMAX 15
#define SPP_PAGE_LINES 64
#define SPP_GHR_N 8
#define SPP_ST_TAG_BITS 16     // signature table: partial page tag
#define SPP_FILTER_TAG_BITS 10 // prefetch filter: partial line tag above the index bits

typedef struct {
  Flag valid;
  Addr page;
  uns last_off;
  uns sig;
  Counter lru;
} Spp_St;

typedef struct {
  uns c_sig;
  int delta[SPP_DELTA_N];
  uns c_delta[SPP_DELTA_N];
} Spp_Pt;

typedef struct {
  Addr tag;
  Flag valid;
  Flag useful;
  Flag diag_rejected;  // evaluation only: installed by a request the queue rejected
} Spp_Filter;

typedef struct {
  Flag valid;
  uns sig;
  uns conf;  // path confidence x100
  uns last_off;
  int delta;
} Spp_Ghr;

typedef struct {
  HWP_Info* hwp_info;
  HWP_Type dest;
  uns8 proc_id;
  Spp_St* st;
  Spp_Pt* pt;
  Spp_Filter* filter;
  Spp_Ghr ghr[SPP_GHR_N];
  Counter lru_clock;
  Counter pf_total;
  Counter pf_useful;
} Spp;

static Spp* spp_mlc = NULL;
static Spp* spp_l0 = NULL;

static inline uns spp_sig_next(uns sig, int delta) {
  uns d = (uns)(delta < 0 ? (((-delta) & 0x3f) | 0x40) : (delta & 0x3f));
  return ((sig << SPP_SIG_SHIFT) ^ d) & SPP_SIG_MASK;
}

static void spp_alloc(Spp* p, HWP* hwp, HWP_Type dest, uns8 proc_id) {
  p->hwp_info = hwp->hwp_info;
  p->dest = dest;
  p->proc_id = proc_id;
  p->st = (Spp_St*)calloc(SPP_ST_N, sizeof(Spp_St));
  p->pt = (Spp_Pt*)calloc(1u << SPP_PT_BITS, sizeof(Spp_Pt));
  p->filter = (Spp_Filter*)calloc(SPP_FILTER_N, sizeof(Spp_Filter));
  p->pf_total = 0;
  p->pf_useful = 0;
}

void pref_spp_init(HWP* hwp) {
  if (!pref_hwp_enabled(hwp))
    return;
  hwp->hwp_info->enabled = TRUE;
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_UMLC)) {
    spp_mlc = (Spp*)calloc(NUM_CORES, sizeof(Spp));
    for (uns i = 0; i < NUM_CORES; i++)
      spp_alloc(&spp_mlc[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_UMLC), i);
  }
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_DCACHE)) {
    spp_l0 = (Spp*)calloc(NUM_CORES, sizeof(Spp));
    for (uns i = 0; i < NUM_CORES; i++)
      spp_alloc(&spp_l0[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_DCACHE), i);
  }
}

static inline uns spp_pt_idx(uns sig) {
  return (sig ^ (sig >> SPP_PT_BITS)) & ((1u << SPP_PT_BITS) - 1);
}

static void spp_pt_update(Spp* p, uns sig, int delta) {
  Spp_Pt* e = &p->pt[spp_pt_idx(sig)];
  int hit = -1, victim = 0;
  for (int i = 0; i < SPP_DELTA_N; i++) {
    if (e->c_delta[i] && e->delta[i] == delta) {
      hit = i;
      break;
    }
    if (e->c_delta[i] < e->c_delta[victim])
      victim = i;
  }
  if (e->c_sig >= SPP_CMAX) {
    // halve all counters to keep ratios
    e->c_sig >>= 1;
    for (int i = 0; i < SPP_DELTA_N; i++)
      e->c_delta[i] >>= 1;
  }
  e->c_sig++;
  if (hit >= 0) {
    e->c_delta[hit]++;
  } else {
    e->delta[victim] = delta;
    e->c_delta[victim] = 1;
  }
}

static inline Spp_Filter* spp_filter_entry(Spp* p, Addr line) {
  return &p->filter[(uns)((line ^ (line >> 10)) & (SPP_FILTER_N - 1))];
}

static inline Addr spp_filter_tag(Addr line) {
  return (line >> 10) & N_BIT_MASK(SPP_FILTER_TAG_BITS);
}

static void spp_filter_install(Spp_Filter* f, Addr line) {
  f->valid = TRUE;
  f->tag = spp_filter_tag(line);
  f->useful = FALSE;
  f->diag_rejected = FALSE;
}

static void spp_filter_demand(Spp* p, Addr line) {
  uns idx = (uns)((line ^ (line >> 10)) & (SPP_FILTER_N - 1));
  Spp_Filter* f = &p->filter[idx];
  if (f->valid && f->tag == ((line >> 10) & N_BIT_MASK(SPP_FILTER_TAG_BITS)) && !f->useful) {
    f->useful = TRUE;
    p->pf_useful++;
    if (f->diag_rejected)
      STAT_EVENT(p->proc_id, SPP_REJECT_CREDIT);  // credit for a prefetch that was never sent
  }
}

static uns spp_alpha(Spp* p) {
  // global accuracy x100, bootstrapped optimistic
  if (p->pf_total < 64)
    return 90;
  uns a = (uns)(100 * p->pf_useful / p->pf_total);
  return a > 95 ? 95 : (a < 10 ? 10 : a);
}

/* Incumbent (spp_fix_filter 0): the filter entry is installed before the enqueue, so a
   rejected candidate both suppresses its retry and later earns usefulness credit. */
static Flag spp_issue(Spp* p, Addr line, Flag to_near) {
  Spp_Filter* f = spp_filter_entry(p, line);
  if (f->valid && f->tag == spp_filter_tag(line)) {
    STAT_EVENT(p->proc_id, SPP_FILTER_HIT);
    if (f->diag_rejected)
      STAT_EVENT(p->proc_id, SPP_FILTER_STALE);
    return TRUE;
  }
  if (!SPP_FIX_FILTER)
    spp_filter_install(f, line);
  HWP_Type dest = to_near ? p->dest : PREF_TO_UL1;
  STAT_EVENT(p->proc_id, SPP_ATTEMPT);
  Flag ok = pref_addto_dest_req_queue(p->proc_id, dest, line, p->hwp_info->id);
  if (!ok) {
    STAT_EVENT(p->proc_id, SPP_Q_REJECT);
    if (!SPP_FIX_FILTER)
      f->diag_rejected = TRUE;
  } else {
    if (SPP_FIX_FILTER)
      spp_filter_install(f, line);
    if (pref_last_queue_result() == PREF_QUEUE_MATCHED)
      STAT_EVENT(p->proc_id, SPP_Q_MATCH);
  }
  if (ok) {
    p->pf_total++;
    if (p->pf_total >= 1024) {
      p->pf_total >>= 1;
      p->pf_useful >>= 1;
    }
    STAT_EVENT(p->proc_id, to_near ? SPP_ISSUE_NEAR : SPP_ISSUE_FAR);
  }
  return ok;
}

static void spp_lookahead(Spp* p, Addr page, uns off, uns sig, uns start_conf) {
  uns conf = start_conf;  // x100
  int cur = (int)off;
  uns depth = 0;
  uns alpha = spp_alpha(p);
  while (depth < SPP_MAX_DEPTH) {
    Spp_Pt* e = &p->pt[spp_pt_idx(sig)];
    if (!e->c_sig)
      break;
    int best = -1;
    for (int i = 0; i < SPP_DELTA_N; i++)
      if (e->c_delta[i] && (best < 0 || e->c_delta[i] > e->c_delta[best]))
        best = i;
    if (best < 0)
      break;
    // issue every delta above the prefetch threshold at this depth
    uns next_conf = 0;
    int next_delta = 0;
    for (int i = 0; i < SPP_DELTA_N; i++) {
      if (!e->c_delta[i])
        continue;
      uns c = conf * (100 * e->c_delta[i] / e->c_sig) / 100;
      if (depth > 0)
        c = c * alpha / 100;
      if (c < SPP_PF_THRESH)
        continue;
      int tgt = cur + e->delta[i];
      if (tgt < 0 || tgt >= SPP_PAGE_LINES) {
        // leaving the page: remember the path so the next page can start from it
        Spp_Ghr* g = &p->ghr[(page ^ (uns)tgt) % SPP_GHR_N];
        g->valid = TRUE;
        g->sig = sig;
        g->conf = c;
        g->last_off = (uns)cur;
        g->delta = e->delta[i];
        continue;
      }
      spp_issue(p, (page * SPP_PAGE_LINES) + (Addr)tgt, c >= SPP_FILL_THRESH);
      if (i == best) {
        next_conf = c;
        next_delta = e->delta[i];
      }
    }
    if (!next_conf)
      break;
    cur += next_delta;
    sig = spp_sig_next(sig, next_delta);
    conf = next_conf;
    depth++;
  }
}

static void spp_train(Spp* p, Addr line_addr) {
  Addr line = line_addr >> LOG2(DCACHE_LINE_SIZE);
  Addr page = line / SPP_PAGE_LINES;
  uns off = (uns)(line % SPP_PAGE_LINES);
  Addr ptag = page & N_BIT_MASK(SPP_ST_TAG_BITS);

  spp_filter_demand(p, line);

  Spp_St* e = NULL;
  Spp_St* victim = &p->st[0];
  for (uns i = 0; i < SPP_ST_N; i++) {
    Spp_St* q = &p->st[i];
    if (q->valid && q->page == ptag) {
      e = q;
      break;
    }
    if (victim->valid && (!q->valid || q->lru < victim->lru))
      victim = q;
  }
  uns sig;
  uns start_conf = 100;
  if (e) {
    int delta = (int)off - (int)e->last_off;
    if (delta == 0) {
      e->lru = ++p->lru_clock;
      return;
    }
    spp_pt_update(p, e->sig, delta);
    e->sig = spp_sig_next(e->sig, delta);
    e->last_off = off;
    sig = e->sig;
  } else {
    // new page: try to continue a path that left an adjacent page
    e = victim;
    memset(e, 0, sizeof(*e));
    e->valid = TRUE;
    e->page = ptag;
    e->last_off = off;
    sig = 0;
    for (uns i = 0; i < SPP_GHR_N; i++) {
      Spp_Ghr* g = &p->ghr[i];
      if (!g->valid)
        continue;
      int expect = ((int)g->last_off + g->delta) & (SPP_PAGE_LINES - 1);
      if ((uns)expect == off) {
        sig = spp_sig_next(g->sig, g->delta);
        start_conf = g->conf;
        g->valid = FALSE;
        break;
      }
    }
    e->sig = sig;
    if (!sig) {
      e->lru = ++p->lru_clock;
      return;
    }
  }
  e->lru = ++p->lru_clock;
  spp_lookahead(p, page, off, sig, start_conf);
}

void pref_spp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  spp_train(&spp_mlc[proc_id], line_addr);
}

void pref_spp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  spp_train(&spp_mlc[proc_id], line_addr);
}

void pref_spp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  spp_filter_demand(&spp_mlc[proc_id], line_addr >> LOG2(DCACHE_LINE_SIZE));
}

void pref_spp_dl0_miss(Addr line_addr, Addr load_PC) {
  spp_train(&spp_l0[0], line_addr);
}

void pref_spp_dl0_hit(Addr line_addr, Addr load_PC) {
  // training on every L1 hit would swamp the tables; train on misses and prefetch hits
}

void pref_spp_dl0_pref_hit(Addr line_addr, Addr load_PC) {
  spp_train(&spp_l0[0], line_addr);
}
