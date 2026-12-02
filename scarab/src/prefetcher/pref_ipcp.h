/***************************************************************************************
 * File         : prefetcher/pref_ipcp.h
 * Description  : Lab4 IPCP-style L1D prefetcher (after Pakalapati & Panda, ISCA 2020).
 *                Each load IP is classified as global stream (GS), constant stride (CS),
 *                complex stride (CPLX, signature of past strides) or next line (NL).
 *                Line-granular, trained on every L1D access (hit, miss, prefetch hit).
 ***************************************************************************************/
#ifndef __PREF_IPCP_H__
#define __PREF_IPCP_H__

#include "pref_common.h"

void pref_ipcp_init(HWP* hwp);
void pref_ipcp_dl0_miss(Addr line_addr, Addr load_PC);
void pref_ipcp_dl0_hit(Addr line_addr, Addr load_PC);
void pref_ipcp_dl0_pref_hit(Addr line_addr, Addr load_PC);
void pref_ipcp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_ipcp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_ipcp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
/* TRUE if the DCACHE IPCP instance holds a confident stride or stream entry for this PC. */
Flag pref_ipcp_pc_covered(Addr load_PC);
Flag pref_ipcp_trigger_covered(Addr line_addr, Addr load_PC);

#endif
