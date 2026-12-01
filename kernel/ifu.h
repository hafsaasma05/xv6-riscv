#ifndef _IFU_H_
#define _IFU_H_

#include "types.h"

#define IFU_SIG_TABLE_SIZE 16
#define IFU_LOOP_BUF_SIZE  8
#define IFU_SHADOW_SLOTS   2

// Measurable metrics for the 3 IFU functionalities
struct ifu_stats {
  uint64 total_fetches;
  uint64 loop_cache_hits;        // SHPC: repeated loop sequence hits
  uint64 memory_reads_saved;     // SHPC: saved memory reads
  uint64 integrity_faults;       // IC-RFG: corrupted/invalid fetches caught
  uint64 rollback_recoveries;    // IC-RFG: clean rollbacks to checkpoint
  uint64 prefetch_hits;          // IDSP: shadow buffer prefetch hits
  uint64 prefetch_misses;        // IDSP: shadow buffer prefetch misses
  uint64 last_good_pc;           // IC-RFG: last verified checkpoint PC
};

struct ifu_state {
  uint64 pc;
  uint64 last_pc;
  uint64  stride;
  uint64 loop_sig[IFU_SIG_TABLE_SIZE];
  uint32 loop_buf[IFU_LOOP_BUF_SIZE];
  int    loop_cached_valid;
  uint64 shadow_pc[IFU_SHADOW_SLOTS];
  uint32 shadow_inst[IFU_SHADOW_SLOTS];
  int    shadow_valid[IFU_SHADOW_SLOTS];
  struct ifu_stats stats;
};

void   ifu_init(void);
uint32 ifu_fetch(uint64 pc, uint32 raw_inst, uint64 stride_hint);
int    ifu_check_integrity(uint64 pc, uint32 inst);
void   ifu_prefetch(uint64 pc, uint64 stride);
void   ifu_print_stats(void);

#endif
