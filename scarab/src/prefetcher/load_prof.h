/***************************************************************************************
 * File         : prefetcher/load_prof.h
 * Description  : Lab4 load-PC profiler (analysis only, --load_prof_on). Records, in
 *                program order at retire, per static load PC: accesses, dcache misses,
 *                MLC/LLC misses of the request it waited on, MLC demand misses per
 *                request, byte-address deltas, unique addresses and the load PC(s) that
 *                produced its address registers (register dataflow taint). Only the
 *                post-warmup region is recorded. Has no effect on timing.
 ***************************************************************************************/
#ifndef __LOAD_PROF_H__
#define __LOAD_PROF_H__

#include "globals/global_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void load_prof_retire(Op* op);
void load_prof_fill(Op* op, Mem_Req* req);
void load_prof_mlc_req_miss(uns8 proc_id, Addr pc);
void load_prof_done(void);

#ifdef __cplusplus
}
#endif

#endif
