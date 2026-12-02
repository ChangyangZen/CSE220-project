/* Minimal stand-ins for the simulator around the Lab4 prefetchers: a fake prefetch request
   queue per destination (accept / match / reject) and the instance registry. */
#include <stdio.h>
#include <stdlib.h>
#include "globals/global_types.h"
#include "globals/global_defs.h"
#include "statistics.h"
#include "prefetcher/pref_common.h"

Stat** global_stat_array;
FILE* mystderr;
FILE* mystdout;
FILE* mystatus;
Counter cycle_count;
static Counter zero_counts[4];
Counter* op_count = zero_counts;
Counter* inst_count = zero_counts;
void breakpoint(const char* file, const int line) { (void)file; (void)line; }
void print_backtrace(void) {}

void stubs_init(void) {
  mystderr = stderr;
  mystdout = stdout;
  mystatus = stderr;
  global_stat_array = calloc(1, sizeof(Stat*));
  global_stat_array[0] = calloc(NUM_GLOBAL_STATS + 1, sizeof(Stat));
}

Counter stat(Stat_Enum s) { return global_stat_array[0][s].count; }

/* ---- fake queues: index by HWP_Type ---- */
#define FQ_MAX 4096
typedef struct { Addr line[FQ_MAX]; int n; int cap; } Fake_Q;
Fake_Q fq[3];
int fq_calls[3];
Addr fq_log[3][FQ_MAX];
int fq_log_n[3];
static Pref_Queue_Result last;

void fq_reset(int cap) {
  for (int d = 0; d < 3; d++) { fq[d].n = 0; fq[d].cap = cap; fq_calls[d] = 0; fq_log_n[d] = 0; }
}
void fq_set_cap(HWP_Type d, int cap) { fq[d].cap = cap; }
void fq_drain(void) { for (int d = 0; d < 3; d++) fq[d].n = 0; }  // requests were sent
int fq_logged(HWP_Type d, Addr line) {
  for (int i = 0; i < fq_log_n[d]; i++) if (fq_log[d][i] == line) return 1;
  return 0;
}

Flag pref_addto_dest_req_queue(uns8 proc_id, HWP_Type dest, Addr line, uns8 id) {
  (void)proc_id; (void)id;
  Fake_Q* q = &fq[dest];
  fq_calls[dest]++;
  for (int i = 0; i < q->n; i++)
    if (q->line[i] == line) { last = PREF_QUEUE_MATCHED; return TRUE; }
  if (q->n >= q->cap) { last = PREF_QUEUE_REJECTED; return FALSE; }
  q->line[q->n++] = line;
  fq_log[dest][fq_log_n[dest]++] = line;
  last = PREF_QUEUE_ADDED;
  return TRUE;
}
Pref_Queue_Result pref_last_queue_result(void) { return last; }

/* registry: hwp ids 1 = ipcp, 2 = spp, 3 = tmp */
int reg_enabled[4][PREF_TRAIN_LEVEL_NUM];
HWP_Type reg_dest[4][PREF_TRAIN_LEVEL_NUM];
Flag pref_hwp_enabled(const HWP* hwp) {
  for (int l = 0; l < PREF_TRAIN_LEVEL_NUM; l++) if (reg_enabled[hwp->hwp_info->id][l]) return TRUE;
  return FALSE;
}
Flag pref_hwp_instance_enabled(const HWP* hwp, Pref_Train_Level lvl) { return reg_enabled[hwp->hwp_info->id][lvl]; }
HWP_Type pref_hwp_instance_dest(const HWP* hwp, Pref_Train_Level lvl) { return reg_dest[hwp->hwp_info->id][lvl]; }
