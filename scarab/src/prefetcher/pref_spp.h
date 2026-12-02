/***************************************************************************************
 * File         : prefetcher/pref_spp.h
 * Description  : Lab4 SPP-style signature path prefetcher (MLC). See pref_spp.c.
 ***************************************************************************************/
#ifndef __PREF_SPP_H__
#define __PREF_SPP_H__

#include "pref_common.h"

void pref_spp_init(HWP* hwp);
void pref_spp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_spp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_spp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_spp_dl0_miss(Addr line_addr, Addr load_PC);
void pref_spp_dl0_hit(Addr line_addr, Addr load_PC);
void pref_spp_dl0_pref_hit(Addr line_addr, Addr load_PC);

#endif
