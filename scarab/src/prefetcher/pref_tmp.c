/***************************************************************************************
 * File         : prefetcher/pref_tmp.c
 * Description  : Lab4 PC-localized temporal prefetcher (in the spirit of Triage, Wu et
 *                al., MICRO 2019) for irregular, pointer-chasing misses. A training table
 *                remembers each load PC's previous miss line; consecutive misses of the
 *                same PC (B then A) are stored as a correlation B -> A in an on-chip,
 *                set-associative metadata table. On a trigger access to A the table is
 *                walked A -> C -> D ... up to the degree, prefetching each successor.
 *                Trained on misses and on first hits to prefetched lines, so chains keep
 *                training once the prefetcher covers them.
 *
 * A DCACHE-trained instance (A[B[i]] and pointer loads that miss the L1D but hit the MLC)
 * skips load PCs the IPCP IP table already predicts, so streams do not wash out the table.
 *
 * Compact metadata: a successor line is stored as a 6-bit pointer into a 64-entry region
 * table (upper line-address bits, 64 MB regions) plus its low 20 line-address bits, and the
 * trigger line as a 10-bit partial tag (aliasing only costs accuracy). Replacement is SRRIP.
 *
 * Hardware budget (defaults: 4096 sets x 12 ways, 256-entry training table, per instance):
 *   metadata : 49152 x (tag 10 + region ptr 6 + low line 20 + conf 2 + rrpv 2)
 *              = 49152 x 40 b (conf 0 encodes an invalid way)          = 240.0 KB
 *   region   : 64 x (valid 1 + line addr >> 20: 22 + lru 6)            =   0.2 KB
 *   training : 256 x (valid 1 + PC tag 16 + last line 42)              =   1.9 KB
 *   total ~242 KB.
 * lab4-opt additions:
 *   tmp_fix_rt: 64 x 16-bit live-reference counts, one per region slot  =   128 B.
 *     A slot is recycled only at zero references (the outgoing reference of the entry being
 *     retargeted/evicted counts as released); when none is free the update is skipped and
 *     the old correlation is kept. The incumbent recycles the LRU slot even while live
 *     correlations still point at it, which silently changes their decoded successor.
 *   tmp_pc_ctx, tmp_l0_deep_conf, tmp_skip_mode, tmp_promote_depth: no new state
 *     (tmp_skip_mode 2 reads a 1-bit signal IPCP produces for the same trigger).
 * ref[] is also maintained (as evaluation-only diagnostics) when tmp_fix_rt is off, and
 * diag_tgt[] keeps each way's true successor only to count stale issues.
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
#include "prefetcher/pref_ipcp.h"
#include "prefetcher/pref_lab4.param.h"
#include "prefetcher/pref_tmp.h"
#include "statistics.h"

#define TMP_TAG_BITS 10
#define TMP_LO_BITS 20
#define TMP_RT_N 64

typedef struct {
  Flag valid;
  uns tag;     // partial tag of the trigger line
  uns rt_idx;  // region-table entry holding the successor's upper line-address bits
  uns lo;      // successor's low TMP_LO_BITS line-address bits
  uns conf;
  uns rrpv;
} Tmp_Ent;

typedef struct {
  Flag valid;
  Addr hi;
  Counter lru;
  uns ref;  // live correlations pointing here (16 b in hardware; <= 49152)
} Tmp_Rt;

typedef struct {
  Flag valid;
  Addr pc;
  Addr last;
} Tmp_Tu;

typedef struct {
  HWP_Info* hwp_info;
  HWP_Type dest;
  uns8 proc_id;
  Tmp_Ent* meta;
  Addr* diag_tgt;  // evaluation only: the successor each way was trained with
  uns sets;
  uns degree;
  uns min_conf;
  uns deep_conf;
  Stat_Enum issue_stat;
  Tmp_Tu* tu;
  Tmp_Rt rt[TMP_RT_N];
  Counter clock;
  Addr pref_hit_line;  // MLC: line whose prefetch-hit notification is followed by the hit call
} Tmp;

static Tmp* tmp_mlc = NULL;
static Tmp* tmp_l0 = NULL;

static void tmp_alloc(Tmp* p, HWP* hwp, HWP_Type dest, uns8 proc_id, uns sets, uns degree) {
  p->hwp_info = hwp->hwp_info;
  p->dest = dest;
  p->proc_id = proc_id;
  p->sets = sets;
  p->degree = degree;
  p->min_conf = TMP_MIN_CONF;
  p->deep_conf = 0;
  p->issue_stat = TMP_ISSUE;
  p->meta = (Tmp_Ent*)calloc((size_t)sets * TMP_WAYS, sizeof(Tmp_Ent));
  p->diag_tgt = (Addr*)calloc((size_t)sets * TMP_WAYS, sizeof(Addr));
  p->tu = (Tmp_Tu*)calloc(TMP_TU_N, sizeof(Tmp_Tu));
}

void pref_tmp_init(HWP* hwp) {
  if (!pref_hwp_enabled(hwp))
    return;
  hwp->hwp_info->enabled = TRUE;
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_UMLC)) {
    tmp_mlc = (Tmp*)calloc(NUM_CORES, sizeof(Tmp));
    for (uns i = 0; i < NUM_CORES; i++)
      tmp_alloc(&tmp_mlc[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_UMLC), i, TMP_SETS, TMP_DEGREE);
  }
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_DCACHE)) {
    tmp_l0 = (Tmp*)calloc(NUM_CORES, sizeof(Tmp));
    for (uns i = 0; i < NUM_CORES; i++) {
      tmp_alloc(&tmp_l0[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_DCACHE), i,
                TMP_L0_SETS ? TMP_L0_SETS : TMP_SETS, TMP_L0_DEGREE ? TMP_L0_DEGREE : TMP_DEGREE);
      tmp_l0[i].issue_stat = TMP_L0_ISSUE;
      if (TMP_L0_MIN_CONF)
        tmp_l0[i].min_conf = TMP_L0_MIN_CONF;
      tmp_l0[i].deep_conf = TMP_L0_DEEP_CONF;
    }
  }
}

/* PC context (tmp_pc_ctx): 20 hashed PC bits; the low bits perturb the set index and the
   bits above them the partial tag, so the tag width and entry count stay fixed. */
static inline Addr tmp_ctx(Addr pc) {
  if (!TMP_PC_CTX)
    return 0;
  return ((pc >> 2) ^ (pc >> 13) ^ (pc >> 24)) & N_BIT_MASK(20);
}

static inline uns tmp_set(Tmp* p, Addr line, Addr ctx) {
  Addr h = line ^ (line >> 12) ^ (line >> 24) ^ ctx;
  return (uns)(h % p->sets);
}

static inline uns tmp_tag(Addr line, Addr ctx) {
  return (uns)(((line >> 12) ^ (line >> 22) ^ (line >> 32) ^ (ctx >> 7)) & N_BIT_MASK(TMP_TAG_BITS));
}

static inline size_t tmp_way_idx(Tmp* p, Tmp_Ent* e) {
  return (size_t)(e - p->meta);
}

/* incumbent region table: returns the entry index for the line's upper bits, allocating
   (LRU) if needed, even when live correlations still reference the victim slot */
static uns tmp_rt_get(Tmp* p, Addr line) {
  Addr hi = line >> TMP_LO_BITS;
  uns victim = 0;
  for (uns i = 0; i < TMP_RT_N; i++) {
    if (p->rt[i].valid && p->rt[i].hi == hi) {
      p->rt[i].lru = ++p->clock;
      return i;
    }
    if (!p->rt[i].valid || (p->rt[victim].valid && p->rt[i].lru < p->rt[victim].lru))
      victim = i;
  }
  if (p->rt[victim].valid) {
    STAT_EVENT(p->proc_id, TMP_RT_REPLACE);
    if (p->rt[victim].ref) {
      STAT_EVENT(p->proc_id, TMP_RT_STALE);
      INC_STAT_EVENT(p->proc_id, TMP_RT_STALE_REFS, p->rt[victim].ref);
    }
  }
  p->rt[victim].valid = TRUE;
  p->rt[victim].hi = hi;
  p->rt[victim].lru = ++p->clock;
  return victim;
}

/* fixed region table: lookup without allocation */
static int tmp_rt_find(Tmp* p, Addr hi) {
  for (uns i = 0; i < TMP_RT_N; i++)
    if (p->rt[i].valid && p->rt[i].hi == hi) {
      p->rt[i].lru = ++p->clock;
      return (int)i;
    }
  return -1;
}

/* fixed region table: allocate a slot no live correlation references. `outgoing` is the slot
   whose one reference the caller is about to release (or -1); it is free if that is its last
   reference. Picks invalid slots first, then LRU. -1 when every slot is still referenced. */
static int tmp_rt_alloc(Tmp* p, Addr hi, int outgoing) {
  int victim = -1;
  for (uns i = 0; i < TMP_RT_N; i++) {
    uns live = p->rt[i].ref - ((int)i == outgoing ? 1 : 0);
    if (p->rt[i].valid && live)
      continue;
    if (victim < 0 || !p->rt[i].valid ||
        (p->rt[victim].valid && p->rt[i].lru < p->rt[victim].lru))
      victim = (int)i;
    if (!p->rt[i].valid)
      break;
  }
  if (victim < 0)
    return -1;
  if (p->rt[victim].valid)
    STAT_EVENT(p->proc_id, TMP_RT_REPLACE);
  p->rt[victim].valid = TRUE;
  p->rt[victim].hi = hi;
  p->rt[victim].lru = ++p->clock;
  return victim;
}

static inline void tmp_ref_move(Tmp* p, int from, uns to) {
  if (from >= 0) {
    ASSERT(p->proc_id, p->rt[from].ref > 0);
    p->rt[from].ref--;
  }
  p->rt[to].ref++;
}

static inline Addr tmp_target(Tmp* p, Tmp_Ent* e) {
  return (p->rt[e->rt_idx].hi << TMP_LO_BITS) | e->lo;
}

static Tmp_Ent* tmp_lookup(Tmp* p, Addr line, Addr ctx) {
  Tmp_Ent* s = &p->meta[(size_t)tmp_set(p, line, ctx) * TMP_WAYS];
  uns tag = tmp_tag(line, ctx);
  for (uns w = 0; w < TMP_WAYS; w++)
    if (s[w].valid && s[w].tag == tag)
      return &s[w];
  return NULL;
}

static Tmp_Ent* tmp_victim(Tmp_Ent* s) {
  for (uns w = 0; w < TMP_WAYS; w++)
    if (!s[w].valid)
      return &s[w];
  for (;;) {
    for (uns w = 0; w < TMP_WAYS; w++)
      if (s[w].rrpv >= 3)
        return &s[w];
    for (uns w = 0; w < TMP_WAYS; w++)
      s[w].rrpv++;
  }
}

static void tmp_record_incumbent(Tmp* p, Addr from, Addr to, Addr ctx) {
  Tmp_Ent* s = &p->meta[(size_t)tmp_set(p, from, ctx) * TMP_WAYS];
  uns tag = tmp_tag(from, ctx);
  uns rt_idx = tmp_rt_get(p, to);
  uns lo = (uns)(to & N_BIT_MASK(TMP_LO_BITS));
  for (uns w = 0; w < TMP_WAYS; w++) {
    Tmp_Ent* e = &s[w];
    if (e->valid && e->tag == tag) {
      if (e->rt_idx == rt_idx && e->lo == lo) {
        if (e->conf < 3)
          e->conf++;
        p->diag_tgt[tmp_way_idx(p, e)] = to;
      } else if (e->conf > 1) {
        e->conf--;  // conf stays >= 1 while valid: conf 0 is the hardware invalid encoding
      } else {
        tmp_ref_move(p, (int)e->rt_idx, rt_idx);
        e->rt_idx = rt_idx;
        e->lo = lo;
        e->conf = 1;
        p->diag_tgt[tmp_way_idx(p, e)] = to;
      }
      e->rrpv = 0;
      return;
    }
  }
  Tmp_Ent* v = tmp_victim(s);
  tmp_ref_move(p, v->valid ? (int)v->rt_idx : -1, rt_idx);
  v->valid = TRUE;
  v->tag = tag;
  v->rt_idx = rt_idx;
  v->lo = lo;
  v->conf = 1;
  v->rrpv = 2;
  p->diag_tgt[tmp_way_idx(p, v)] = to;
  STAT_EVENT(p->proc_id, TMP_META_INSERT);
}

/* Reference counts change only when a correlation's successor actually changes. */
static void tmp_record_fixed(Tmp* p, Addr from, Addr to, Addr ctx) {
  Tmp_Ent* s = &p->meta[(size_t)tmp_set(p, from, ctx) * TMP_WAYS];
  uns tag = tmp_tag(from, ctx);
  Addr hi = to >> TMP_LO_BITS;
  int slot = tmp_rt_find(p, hi);
  uns lo = (uns)(to & N_BIT_MASK(TMP_LO_BITS));
  for (uns w = 0; w < TMP_WAYS; w++) {
    Tmp_Ent* e = &s[w];
    if (e->valid && e->tag == tag) {
      if (slot >= 0 && e->rt_idx == (uns)slot && e->lo == lo) {
        if (e->conf < 3)
          e->conf++;
      } else if (e->conf > 1) {
        e->conf--;
      } else {
        int ns = slot >= 0 ? slot : tmp_rt_alloc(p, hi, (int)e->rt_idx);
        if (ns < 0) {
          STAT_EVENT(p->proc_id, TMP_TRAIN_SKIP);  // keep the old correlation
          e->rrpv = 0;
          return;
        }
        tmp_ref_move(p, (int)e->rt_idx, (uns)ns);
        e->rt_idx = (uns)ns;
        e->lo = lo;
        e->conf = 1;
        p->diag_tgt[tmp_way_idx(p, e)] = to;
      }
      e->rrpv = 0;
      return;
    }
  }
  Tmp_Ent* v = tmp_victim(s);
  int outgoing = v->valid ? (int)v->rt_idx : -1;
  int ns = slot >= 0 ? slot : tmp_rt_alloc(p, hi, outgoing);
  if (ns < 0) {
    STAT_EVENT(p->proc_id, TMP_TRAIN_SKIP);  // keep the victim
    return;
  }
  tmp_ref_move(p, outgoing, (uns)ns);
  v->valid = TRUE;
  v->tag = tag;
  v->rt_idx = (uns)ns;
  v->lo = lo;
  v->conf = 1;
  v->rrpv = 2;
  p->diag_tgt[tmp_way_idx(p, v)] = to;
  STAT_EVENT(p->proc_id, TMP_META_INSERT);
}

static void tmp_record(Tmp* p, Addr from, Addr to, Addr ctx) {
  if (TMP_FIX_RT)
    tmp_record_fixed(p, from, to, ctx);
  else
    tmp_record_incumbent(p, from, to, ctx);
}

static void tmp_prefetch(Tmp* p, Addr line, Addr ctx) {
  Addr cur = line;
  for (uns d = 0; d < p->degree; d++) {
    Tmp_Ent* e = tmp_lookup(p, cur, ctx);
    uns need = (d > 0 && p->deep_conf) ? p->deep_conf : p->min_conf;
    if (!e || e->conf < need)
      break;
    if (d < TMP_PROMOTE_DEPTH)
      e->rrpv = 0;
    Addr tgt = tmp_target(p, e);
    if (tgt == line || tgt == cur)
      break;  // tiny loop
    if (tgt != p->diag_tgt[tmp_way_idx(p, e)])
      STAT_EVENT(p->proc_id, TMP_STALE_ISSUE);
    STAT_EVENT(p->proc_id, TMP_ATTEMPT);
    if (pref_addto_dest_req_queue(p->proc_id, p->dest, tgt, p->hwp_info->id)) {
      STAT_EVENT(p->proc_id, p->issue_stat);
      STAT_EVENT(p->proc_id, TMP_ISSUE_D1 + (d < 3 ? d : 3));
      if (pref_last_queue_result() == PREF_QUEUE_MATCHED)
        STAT_EVENT(p->proc_id, TMP_Q_MATCH);
    } else {
      STAT_EVENT(p->proc_id, TMP_Q_REJECT);
    }
    cur = tgt;
  }
}

static void tmp_train(Tmp* p, Addr line_addr, Addr pc, Flag prefetch_now) {
  if (!pc)
    return;
  Addr line = line_addr >> LOG2(DCACHE_LINE_SIZE);
  Addr ctx = tmp_ctx(pc);
  uns i = (uns)((pc ^ (pc >> 8) ^ (pc >> 16)) % TMP_TU_N);
  Addr pc_tag = (pc >> 2) & 0xffff;  // 16-bit partial PC tag
  Tmp_Tu* t = &p->tu[i];
  if (t->valid && t->pc == pc_tag) {
    if (t->last != line)
      tmp_record(p, t->last, line, ctx);
  } else {
    t->valid = TRUE;
    t->pc = pc_tag;
  }
  t->last = line;
  if (prefetch_now)
    tmp_prefetch(p, line, ctx);
}

void pref_tmp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  tmp_train(&tmp_mlc[proc_id], line_addr, load_PC, TRUE);
}

/* The MLC reports a first hit to a prefetched line with the prefetch's own (empty) PC and
   then reports the same access as a hit carrying the demand PC: remember the line here
   and train in the hit callback. */
void pref_tmp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  tmp_mlc[proc_id].pref_hit_line = line_addr;
}

void pref_tmp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  Tmp* p = &tmp_mlc[proc_id];
  if (p->pref_hit_line != line_addr)
    return;
  p->pref_hit_line = 0;
  tmp_train(p, line_addr, load_PC, TRUE);
}

/* DCACHE instance: skip triggers IPCP already handles (IPCP's callback runs first). */
static Flag tmp_l0_skip(Addr line_addr, Addr load_PC) {
  if (!TMP_SKIP_IPCP)
    return FALSE;
  Flag skip;
  switch (TMP_SKIP_MODE) {
    case 0:
      skip = FALSE;
      break;
    case 2:
      skip = pref_ipcp_trigger_covered(line_addr, load_PC);
      break;
    default:
      skip = pref_ipcp_pc_covered(load_PC);
      break;
  }
  if (skip)
    STAT_EVENT(0, TMP_SKIP_TRIG);
  return skip;
}

void pref_tmp_dl0_miss(Addr line_addr, Addr load_PC) {
  if (tmp_l0_skip(line_addr, load_PC))
    return;
  tmp_train(&tmp_l0[0], line_addr, load_PC, TRUE);
}

void pref_tmp_dl0_pref_hit(Addr line_addr, Addr load_PC) {
  if (tmp_l0_skip(line_addr, load_PC))
    return;
  tmp_train(&tmp_l0[0], line_addr, load_PC, TRUE);
}
