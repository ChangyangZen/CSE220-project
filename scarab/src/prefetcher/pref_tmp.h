/***************************************************************************************
 * File         : prefetcher/pref_tmp.h
 * Description  : Lab4 PC-localized temporal (correlation) prefetcher. See pref_tmp.c.
 ***************************************************************************************/
#ifndef __PREF_TMP_H__
#define __PREF_TMP_H__

#include "pref_common.h"

void pref_tmp_init(HWP* hwp);
void pref_tmp_umlc_miss(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_tmp_umlc_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_tmp_umlc_pref_hit(uns8 proc_id, Addr line_addr, Addr load_PC, uns32 global_hist);
void pref_tmp_dl0_miss(Addr line_addr, Addr load_PC);
void pref_tmp_dl0_pref_hit(Addr line_addr, Addr load_PC);

#endif
