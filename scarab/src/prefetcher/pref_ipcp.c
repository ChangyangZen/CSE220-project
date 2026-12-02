/***************************************************************************************
 * File         : prefetcher/pref_ipcp.c
 * Description  : Lab4 IPCP-style prefetcher. See pref_ipcp.h.
 *
 * Hardware budget (defaults: 256 IPs, 512 CSPT, 16 RST, 256 RR, 1024 tracker). The
 * simulated tables store and compare exactly these widths (partial tags alias like hardware):
 *   IP table : 256 x (valid 1 + tag 10 + last line 24 + stride 7 + conf 2 + sig 9 +
 *              stream 1 + dir 1)                                     = 256 x 55 b  = 1760 B
 *   CSPT     : 512 x (stride 7 + conf 2)                             = 512 x  9 b  =  576 B
 *   RST      : 16 x (valid 1 + region tag 30 + bitmap 32 + count 6 + dir 5 + last off 5 +
 *              lru 4 + dense 1)                                      =  16 x 84 b  =  168 B
 *   RR filter: 256 x (valid 1 + tag 16 + level 1)                    = 256 x 18 b  =  576 B
 *   tracker  : 1024 x (tag 14 + class 3 (0 = empty) + shadow 1)      = 1024 x 18 b = 2304 B
 *   class accuracy counters: 4 x 2 x 16 b + 4 x 3 b scale            =               18 B
 *   total 5402 B (5.3 KB) per instance.
 * lab4-opt additions (charged only when enabled, see analysis/BUDGET.md):
 *   lead controller (ipcp_lead_ctrl): 2 classes x (attempts 9 + rejects 9 + timely 9 +
 *              late 9 + lead state 2)                                =    76 b  =   10 B
 *   trigger coverage (tmp_skip_mode 2): 1 bit, valid for the current trigger only.
 * Diagnostic arrays (rr_why) and the IPCP_* statistics are evaluation-only.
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
#include "statistics.h"

enum { IPCP_NONE = 0, IPCP_GS, IPCP_CS, IPCP_CPLX, IPCP_NL, IPCP_NCLASS };

typedef struct {
  Flag valid;
  Addr tag;
  Addr last_line;
  int stride;
  uns conf;
  uns sig;
  Flag stream;  // last region it touched is dense
  int dir;      // stream direction (+1/-1)
} Ipcp_Ip;

typedef struct {
  int stride;
  uns conf;
} Ipcp_Cspt;

typedef struct {
  Flag valid;
  Addr region;
  uns32 bitmap;
  uns count;
  int dir;  // saturating +/- counter of in-region line deltas
  uns last_off;
  Counter lru;
  Flag dense;
} Ipcp_Rst;

typedef struct {
  Addr tag;
  uns8 cls;
  Flag shadow;  // candidate of a switched-off class: tracked for accuracy, never sent
} Ipcp_Trk;

enum { RR_WHY_REAL = 0, RR_WHY_REJECTED, RR_WHY_SHADOW };  // diagnostics only

typedef struct {
  uns attempts, rejects, timely, late;  // current window
  uns state;                            // index into ipcp_lead_states
} Ipcp_Lead;

typedef struct {
  HWP_Info* hwp_info;
  HWP_Type dest;
  uns8 proc_id;
  Ipcp_Ip* ip;
  Ipcp_Cspt* cspt;
  Ipcp_Rst* rst;
  Addr* rr;
  Ipcp_Trk* trk;
  uns trk_n;
  Counter issued[IPCP_NCLASS];
  Counter useful[IPCP_NCLASS];
  uns degree_scale[IPCP_NCLASS];  // 1..4, degree = base * scale / 4; 0 = class off (shadow only)
  Counter lru_clock;
  Ipcp_Lead lead[IPCP_NCLASS];
  /* current trigger (TMP coverage, tmp_skip_mode 2) */
  Addr trig_line;
  Addr trig_pc;
  Flag trig_real;
  uns8* rr_why;  // evaluation only: why each recent-request entry was installed
} Ipcp;

static const uns ipcp_lead_states[3] = {0, 2, 4};
#define IPCP_LEAD_CTR_MAX 511  // controller counters are 9 bits (ipcp_lead_win must be <= 511)

static Ipcp* ipcp_l0 = NULL;   // trained at DCACHE (one per core)
static Ipcp* ipcp_mlc = NULL;  // trained at MLC

#define IPCP_SIG_MASK(p) (N_BIT_MASK(IPCP_CSPT_BITS))
#define LINE(a) ((a) >> LOG2(DCACHE_LINE_SIZE))

/* stored field widths (see the budget above) */
#define IPCP_LAST_BITS 24     // IP table: low line-address bits, enough for a 7-bit stride
#define IPCP_RST_TAG_BITS 30  // region stream table: partial 2KB-region number
#define IPCP_RR_TAG_BITS 16   // recent-request filter: partial line tag
#define IPCP_TRK_TAG_BITS 14  // accuracy tracker: partial line tag
#define IPCP_RR_VALID ((Addr)1 << 20)

static void ipcp_alloc(Ipcp* p, HWP* hwp, HWP_Type dest, uns8 proc_id) {
  p->hwp_info = hwp->hwp_info;
  p->dest = dest;
  p->proc_id = proc_id;
  p->ip = (Ipcp_Ip*)calloc(1u << IPCP_IP_TABLE_BITS, sizeof(Ipcp_Ip));
  p->cspt = (Ipcp_Cspt*)calloc(1u << IPCP_CSPT_BITS, sizeof(Ipcp_Cspt));
  p->rst = (Ipcp_Rst*)calloc(IPCP_RST_N, sizeof(Ipcp_Rst));
  p->rr = (Addr*)calloc(IPCP_RR_N, sizeof(Addr));
  p->rr_why = (uns8*)calloc(IPCP_RR_N, sizeof(uns8));
  p->trk_n = 1024;
  ASSERTM(proc_id, !IPCP_LEAD_CTRL || IPCP_LEAD_WIN <= IPCP_LEAD_CTR_MAX, "ipcp_lead_win must fit 9 bits\n");
  p->trk = (Ipcp_Trk*)calloc(p->trk_n, sizeof(Ipcp_Trk));
  for (uns c = 0; c < IPCP_NCLASS; c++)
    p->degree_scale[c] = 4;
}

void pref_ipcp_init(HWP* hwp) {
  if (!pref_hwp_enabled(hwp))
    return;
  hwp->hwp_info->enabled = TRUE;
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_DCACHE)) {
    ipcp_l0 = (Ipcp*)calloc(NUM_CORES, sizeof(Ipcp));
    for (uns i = 0; i < NUM_CORES; i++)
      ipcp_alloc(&ipcp_l0[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_DCACHE), i);
  }
  if (pref_hwp_instance_enabled(hwp, PREF_TRAIN_LEVEL_UMLC)) {
    ipcp_mlc = (Ipcp*)calloc(NUM_CORES, sizeof(Ipcp));
    for (uns i = 0; i < NUM_CORES; i++)
      ipcp_alloc(&ipcp_mlc[i], hwp, pref_hwp_instance_dest(hwp, PREF_TRAIN_LEVEL_UMLC), i);
  }
}

/* ---- accuracy tracking: which class prefetched a line ---- */
static inline uns trk_idx(Ipcp* p, Addr line) {
  return (uns)((line ^ (line >> 10)) & (p->trk_n - 1));
}

static inline Addr trk_tag(Addr line) {
  return (line >> 10) & N_BIT_MASK(IPCP_TRK_TAG_BITS);  // bits above the 10 index bits
}

static void trk_insert(Ipcp* p, Addr line, uns8 cls, Flag shadow) {
  Ipcp_Trk* t = &p->trk[trk_idx(p, line)];
  t->tag = trk_tag(line);
  t->cls = cls;
  t->shadow = shadow;
}

static void trk_use(Ipcp* p, Addr line, Flag late) {
  Ipcp_Trk* t = &p->trk[trk_idx(p, line)];
  if (t->tag == trk_tag(line) && t->cls) {
    p->useful[t->cls]++;
    if (!t->shadow) {
      STAT_EVENT(p->proc_id, IPCP_USEFUL_GS + t->cls - IPCP_GS);
      if (late && (t->cls == IPCP_GS || t->cls == IPCP_CS))
        STAT_EVENT(p->proc_id, t->cls == IPCP_GS ? IPCP_LATE_GS : IPCP_LATE_CS);
      if (t->cls == IPCP_GS || t->cls == IPCP_CS) {
        uns* ctr = late ? &p->lead[t->cls].late : &p->lead[t->cls].timely;
        if (*ctr < IPCP_LEAD_CTR_MAX)  // 9-bit saturating counter
          (*ctr)++;
      }
    }
    t->cls = IPCP_NONE;  // count once
  }
}

/* ---- lead (prefetch distance) ---- */
static uns ipcp_lead(Ipcp* p, uns cls) {
  if (IPCP_LEAD_CTRL)
    return ipcp_lead_states[p->lead[cls].state];
  return cls == IPCP_GS ? IPCP_GS_LEAD : cls == IPCP_CS ? IPCP_CS_LEAD : 0;
}

/* One real candidate attempt of a stream/stride class reached the queue. At the end of a
   window of IPCP_LEAD_WIN attempts, move the lead one state: up when useful predictions
   often matched a later demand miss (late) and the queue was not rejecting, down when the
   queue rejects or usefulness falls. */
static void ipcp_lead_attempt(Ipcp* p, uns cls, Flag rejected) {
  if (!IPCP_LEAD_CTRL || (cls != IPCP_GS && cls != IPCP_CS))
    return;
  Ipcp_Lead* l = &p->lead[cls];
  l->attempts++;
  if (rejected)
    l->rejects++;
  if (l->attempts < IPCP_LEAD_WIN)
    return;
  uns useful = l->timely + l->late;
  uns att = l->attempts;
  if (100 * l->rejects >= IPCP_LEAD_DOWN_REJ * att || 100 * useful < IPCP_LEAD_DOWN_USEFUL * att) {
    if (l->state > 0) {
      l->state--;
      STAT_EVENT(p->proc_id, IPCP_LEAD_DOWN);
    }
  } else if (useful && 100 * l->late >= IPCP_LEAD_UP_LATE * useful && 100 * useful >= IPCP_LEAD_UP_USEFUL * att &&
             100 * l->rejects <= IPCP_LEAD_UP_REJ * att) {
    if (l->state < 2) {
      l->state++;
      STAT_EVENT(p->proc_id, IPCP_LEAD_UP);
    }
  }
  l->attempts = l->rejects = l->timely = l->late = 0;
}

static void ipcp_update_throttle(Ipcp* p, uns cls) {
  if (!IPCP_ACC_THROTTLE)
    return;
  if (p->issued[cls] < 256)
    return;
  // accuracy over the last window of 256 issued (or shadow-issued) prefetches of this class
  double acc = (double)p->useful[cls] / (double)p->issued[cls];
  if (p->degree_scale[cls] == 0) {
    if (100.0 * acc >= 2.0 * IPCP_OFF_ACC)
      p->degree_scale[cls] = 1;  // shadow candidates became useful: switch the class back on
  } else if (IPCP_OFF_ACC && (IPCP_OFF_CLASSES & (1u << cls)) && 100.0 * acc < IPCP_OFF_ACC)
    p->degree_scale[cls] = 0;
  else if (acc < 0.20 && p->degree_scale[cls] > 1)
    p->degree_scale[cls]--;
  else if (acc > 0.50 && p->degree_scale[cls] < 4)
    p->degree_scale[cls]++;
  p->issued[cls] = 0;
  p->useful[cls] = 0;
}

/* ---- recent-request filter (entries carry a level bit: an MLC-only far prefetch must not
   suppress the later L1D prefetch of the same line) ---- */
static inline uns rr_idx(Addr line, Flag to_mlc) {
  return (uns)((line ^ (line >> 8) ^ (Addr)(to_mlc ? 1 : 0)) % IPCP_RR_N);
}

static inline Addr rr_tag(Addr line, Flag to_mlc) {
  return IPCP_RR_VALID | (((line >> 8) & N_BIT_MASK(IPCP_RR_TAG_BITS)) << 1) | (to_mlc ? 1 : 0);
}

static inline void note_real(Ipcp* p, uns8 cls) {
  if (cls == IPCP_GS || cls == IPCP_CS)
    p->trig_real = TRUE;
}

/* Incumbent (ipcp_fix_rr 0): the recent-request entry is installed before the enqueue, so a
   queue rejection or a shadow (switched-off class) candidate suppresses later real requests
   for the line. Fixed: lookup first, commit only a real request the queue accepted or
   matched; shadow candidates are deduplicated in the accuracy tracker instead. */
static Flag ipcp_issue(Ipcp* p, Addr base_line, Addr line, uns8 cls, Flag to_mlc) {
  if (!IPCP_CROSS_PAGE && (line >> 6) != (base_line >> 6))
    return FALSE;  // 4KB page = 64 lines
  const Flag shadow = p->degree_scale[cls] == 0;
  const uns idx = rr_idx(line, to_mlc);
  const Addr tag = rr_tag(line, to_mlc);
  if (!IPCP_FIX_RR) {
    if (p->rr[idx] == tag) {
      if (!shadow) {
        STAT_EVENT(p->proc_id, IPCP_RR_FILTER);
        if (p->rr_why[idx] == RR_WHY_REJECTED)
          STAT_EVENT(p->proc_id, IPCP_RR_SUPPRESS_REJ);
        else if (p->rr_why[idx] == RR_WHY_SHADOW)
          STAT_EVENT(p->proc_id, IPCP_RR_SUPPRESS_SHADOW);
        note_real(p, cls);
      }
      return TRUE;
    }
    p->rr[idx] = tag;
    p->rr_why[idx] = shadow ? RR_WHY_SHADOW : RR_WHY_REAL;
  } else if (p->rr[idx] == tag) {  // lookup only: already really requested
    if (!shadow) {
      STAT_EVENT(p->proc_id, IPCP_RR_FILTER);
      note_real(p, cls);
    }
    return TRUE;
  }
  if (shadow) {
    if (IPCP_FIX_RR) {
      Ipcp_Trk* t = &p->trk[trk_idx(p, line)];
      if (t->cls == cls && t->shadow && t->tag == trk_tag(line)) {
        STAT_EVENT(p->proc_id, IPCP_SHADOW_DUP);
        return TRUE;
      }
    }
    p->issued[cls]++;
    trk_insert(p, line, cls, TRUE);
    STAT_EVENT(p->proc_id, IPCP_SHADOW_ISSUE);
    ipcp_update_throttle(p, cls);
    return TRUE;
  }
  HWP_Type dest = to_mlc ? PREF_TO_UMLC : p->dest;
  STAT_EVENT(p->proc_id, IPCP_ATTEMPT);
  Flag ok = pref_addto_dest_req_queue(p->proc_id, dest, line, p->hwp_info->id);
  ipcp_lead_attempt(p, cls, !ok);
  if (ok) {
    if (IPCP_FIX_RR)
      p->rr[idx] = tag;
    p->rr_why[idx] = RR_WHY_REAL;
    if (pref_last_queue_result() == PREF_QUEUE_MATCHED)
      STAT_EVENT(p->proc_id, IPCP_Q_MATCH);
    p->issued[cls]++;
    trk_insert(p, line, cls, FALSE);
    STAT_EVENT(p->proc_id, IPCP_ISSUE_GS + cls - IPCP_GS);
    ipcp_update_throttle(p, cls);
    note_real(p, cls);
  } else {
    STAT_EVENT(p->proc_id, IPCP_Q_REJECT);
    if (!IPCP_FIX_RR)
      p->rr_why[idx] = RR_WHY_REJECTED;
  }
  return ok;
}

static uns scaled(Ipcp* p, uns cls, uns base) {
  if (p->degree_scale[cls] == 0)
    return base ? 1 : 0;  // switched off: one shadow candidate keeps the accuracy estimate alive
  uns d = (base * p->degree_scale[cls] + 3) / 4;
  return d;
}

/* ---- region stream table (2KB regions = 32 lines) ---- */
static Ipcp_Rst* rst_update(Ipcp* p, Addr line) {
  const Addr rmask = N_BIT_MASK(IPCP_RST_TAG_BITS);
  Addr region = (line >> 5) & rmask;
  uns off = (uns)(line & 31);
  Ipcp_Rst* r = NULL;
  Ipcp_Rst* victim = &p->rst[0];
  for (uns i = 0; i < IPCP_RST_N; i++) {
    Ipcp_Rst* q = &p->rst[i];
    if (q->valid && q->region == region) {
      r = q;
      break;
    }
    if (victim->valid && (!q->valid || q->lru < victim->lru))
      victim = q;
  }
  if (!r) {
    // new region: inherit density/direction from the previous region if it was dense
    Ipcp_Rst* prev = NULL;
    for (uns i = 0; i < IPCP_RST_N; i++)
      if (p->rst[i].valid &&
          (p->rst[i].region == ((region - 1) & rmask) || p->rst[i].region == ((region + 1) & rmask)) &&
          p->rst[i].dense)
        prev = &p->rst[i];
    int inherited_dir = 0;
    if (prev) {
      inherited_dir = prev->region == ((region - 1) & rmask) ? 4 : -4;
      if (prev == victim)
        STAT_EVENT(p->proc_id, IPCP_DIR_VICTIM);
    }
    r = victim;
    memset(r, 0, sizeof(*r));
    r->valid = TRUE;
    r->region = region;
    r->last_off = off;
    if (prev) {
      r->dense = TRUE;
      // incumbent: reads prev after the clear, so a victimised lower neighbour reads as upper
      r->dir = IPCP_FIX_DIR ? inherited_dir : (prev->region == ((region - 1) & rmask) ? 4 : -4);
    }
  }
  r->lru = ++p->lru_clock;
  if (!(r->bitmap & (1u << off))) {
    r->bitmap |= 1u << off;
    r->count++;
  }
  if (off > r->last_off && r->dir < 8)
    r->dir++;
  else if (off < r->last_off && r->dir > -8)
    r->dir--;
  r->last_off = off;
  if (r->count >= IPCP_GS_DENSE)
    r->dense = TRUE;
  return r;
}

static inline uns ipcp_ip_idx(Addr pc) {
  uns n = 1u << IPCP_IP_TABLE_BITS;
  return (uns)((pc ^ (pc >> IPCP_IP_TABLE_BITS) ^ (pc >> (2 * IPCP_IP_TABLE_BITS))) & (n - 1));
}

static inline Addr ipcp_ip_tag(Addr pc) {
  return (pc >> IPCP_IP_TABLE_BITS) & 0x3ff;
}

Flag pref_ipcp_pc_covered(Addr pc) {
  if (!ipcp_l0 || !pc)
    return FALSE;
  Ipcp_Ip* e = &ipcp_l0[0].ip[ipcp_ip_idx(pc)];
  return e->valid && e->tag == ipcp_ip_tag(pc) && (e->conf >= 2 || e->stream);
}

/* TRUE when IPCP's training on this same trigger (it runs before TMP in the callback
   order) produced a confident stream or constant-stride prediction that is represented by
   a real request: accepted or matched by the queue, or already in the recent-request
   filter. Shadow-only predictions and queue rejections do not count. */
Flag pref_ipcp_trigger_covered(Addr line_addr, Addr pc) {
  if (!ipcp_l0 || !pc)
    return FALSE;
  Ipcp* p = &ipcp_l0[0];
  return p->trig_real && p->trig_pc == pc && p->trig_line == LINE(line_addr);
}

static void ipcp_train(Ipcp* p, Addr line_addr, Addr pc, Flag miss) {
  p->trig_real = FALSE;
  p->trig_pc = pc;
  p->trig_line = LINE(line_addr);
  if (!pc)
    return;
  Addr line = LINE(line_addr);
  uns idx = ipcp_ip_idx(pc);
  Addr tag = ipcp_ip_tag(pc);
  Ipcp_Ip* e = &p->ip[idx];

  Ipcp_Rst* r = IPCP_GS_ON ? rst_update(p, line) : NULL;

  if (!e->valid || e->tag != tag) {
    // IPCP: simple replacement on tag mismatch
    memset(e, 0, sizeof(*e));
    e->valid = TRUE;
    e->tag = tag;
    e->last_line = line & N_BIT_MASK(IPCP_LAST_BITS);
    if (miss && IPCP_NL_ON)
      ipcp_issue(p, line, line + 1, IPCP_NL, FALSE);
    return;
  }

  // stride from the stored low IPCP_LAST_BITS line bits (sign-extended difference)
  int64 raw = (int64)((line - e->last_line) & N_BIT_MASK(IPCP_LAST_BITS));
  if (raw >= ((int64)1 << (IPCP_LAST_BITS - 1)))
    raw -= (int64)1 << IPCP_LAST_BITS;
  if (raw == 0)
    return;  // same line: nothing to learn
  if (raw > 63 || raw < -63) {
    // beyond the 7-bit stride field: no learnable stride, restart the signature
    e->last_line = line & N_BIT_MASK(IPCP_LAST_BITS);
    if (e->conf > 0)
      e->conf--;
    e->sig = 0;
    if (IPCP_CLEAR_STREAM_JUMP)
      e->stream = FALSE;  // stale stream evidence would keep the PC "covered" for TMP
    if (miss && IPCP_NL_ON)
      ipcp_issue(p, line, line + 1, IPCP_NL, FALSE);
    return;
  }
  int stride = (int)raw;

  // constant stride
  if (stride == e->stride) {
    if (e->conf < 3)
      e->conf++;
  } else {
    if (e->conf > 0)
      e->conf--;
    if (e->conf == 0)
      e->stride = stride;
  }
  // complex stride: CSPT indexed by the signature before this stride
  Ipcp_Cspt* c = &p->cspt[e->sig];
  if (c->stride == stride) {
    if (c->conf < 3)
      c->conf++;
  } else {
    if (c->conf > 0)
      c->conf--;
    if (c->conf == 0)
      c->stride = stride;
  }
  e->sig = ((e->sig << 1) ^ (uns)(stride & 0x7f)) & IPCP_SIG_MASK(p);
  e->stream = r && r->dense;
  if (r)
    e->dir = r->dir >= 0 ? 1 : -1;
  e->last_line = line & N_BIT_MASK(IPCP_LAST_BITS);

  // ---- prefetch ----
  if (IPCP_GS_ON && e->stream) {
    uns deg = scaled(p, IPCP_GS, IPCP_GS_DEGREE);
    int64 lead = (int64)ipcp_lead(p, IPCP_GS);
    INC_STAT_EVENT(p->proc_id, IPCP_LEAD_GS_SUM, lead);
    for (uns k = 1; k <= deg; k++)
      ipcp_issue(p, line, line + e->dir * (lead + (int64)k), IPCP_GS, FALSE);
    for (uns k = deg + 1; k <= deg + IPCP_MLC_DEGREE; k++)
      ipcp_issue(p, line, line + e->dir * (lead + (int64)k), IPCP_GS, TRUE);
    return;
  }
  if (IPCP_CS_ON && e->conf >= 2) {
    uns deg = scaled(p, IPCP_CS, IPCP_CS_DEGREE);
    int64 lead = (int64)ipcp_lead(p, IPCP_CS);
    INC_STAT_EVENT(p->proc_id, IPCP_LEAD_CS_SUM, lead);
    for (uns k = 1; k <= deg; k++)
      ipcp_issue(p, line, line + (int64)e->stride * (lead + (int64)k), IPCP_CS, FALSE);
    for (uns k = deg + 1; k <= deg + IPCP_MLC_DEGREE; k++)
      ipcp_issue(p, line, line + (int64)e->stride * (lead + (int64)k), IPCP_CS, TRUE);
    return;
  }
  if (IPCP_CPLX_ON) {
    uns sig = e->sig;
    Addr a = line;
    uns deg = scaled(p, IPCP_CPLX, IPCP_CPLX_DEGREE);
    Flag any = FALSE;
    for (uns k = 0; k < deg; k++) {
      Ipcp_Cspt* q = &p->cspt[sig];
      if (q->conf < 2 || q->stride == 0)
        break;
      a = a + (int64)q->stride;
      ipcp_issue(p, line, a, IPCP_CPLX, FALSE);
      any = TRUE;
      sig = ((sig << 1) ^ (uns)(q->stride & 0x7f)) & IPCP_SIG_MASK(p);
    }
    if (any)
      return;
  }
  if (IPCP_NL_ON && (miss || !IPCP_NL_MISS_ONLY))
    ipcp_issue(p, line, line + 1, IPCP_NL, FALSE);
}

void pref_ipcp_dl0_miss(Addr line_addr, Addr load_PC) {
  Ipcp* p = &ipcp_l0[0];
  trk_use(p, LINE(line_addr), TRUE);  // late prefetch still counts as useful
  ipcp_train(p, line_addr, load_PC, TRUE);
}

void pref_ipcp_dl0_hit(Addr line_addr, Addr load_PC) {
  ipcp_train(&ipcp_l0[0], line_addr, load_PC, FALSE);
}

void pref_ipcp_dl0_pref_hit(Addr line_addr, Addr load_PC) {
  Ipcp* p = &ipcp_l0[0];
  trk_use(p, LINE(line_addr), FALSE);
  ipcp_train(p, line_addr, load_PC, FALSE);
}

void pref_ipcp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  Ipcp* p = &ipcp_mlc[proc_id];
  trk_use(p, LINE(line_addr), TRUE);
  ipcp_train(p, line_addr, load_PC, TRUE);
}

void pref_ipcp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  ipcp_train(&ipcp_mlc[proc_id], line_addr, load_PC, FALSE);
}

void pref_ipcp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist) {
  trk_use(&ipcp_mlc[proc_id], LINE(line_addr), FALSE);
}
