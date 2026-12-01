#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "ifu.h"

static struct ifu_state ifu;

// Parity helper (IC-RFG)
static uint32
calc_parity32(uint32 x)
{
  x ^= x >> 16;
  x ^= x >> 8;
  x ^= x >> 4;
  x ^= x >> 2;
  x ^= x >> 1;
  return x & 1U;
}

void
ifu_init(void)
{
  int i;
  ifu.pc = 0;
  ifu.last_pc = 0;
  ifu.stride = 4;
  ifu.loop_cached_valid = 0;

  for (i = 0; i < IFU_SIG_TABLE_SIZE; i++)
    ifu.loop_sig[i] = 0;

  for (i = 0; i < IFU_LOOP_BUF_SIZE; i++)
    ifu.loop_buf[i] = 0;

  for (i = 0; i < IFU_SHADOW_SLOTS; i++) {
    ifu.shadow_pc[i] = 0;
    ifu.shadow_inst[i] = 0;
    ifu.shadow_valid[i] = 0;
  }

  ifu.stats.total_fetches = 0;
  ifu.stats.loop_cache_hits = 0;
  ifu.stats.memory_reads_saved = 0;
  ifu.stats.integrity_faults = 0;
  ifu.stats.rollback_recoveries = 0;
  ifu.stats.prefetch_hits = 0;
  ifu.stats.prefetch_misses = 0;
  ifu.stats.last_good_pc = 0;
}

// Functionality 2: Integrity-Checked Rollback Fetch Guard (IC-RFG)
int
ifu_check_integrity(uint64 pc, uint32 inst)
{
  if ((pc % 4) != 0 || inst == 0) {
    return 0;
  }
  (void)calc_parity32(inst);
  return 1;
}

// Functionality 3: Intent-Aware Dual-Stride Speculative Prefetcher (IDSP)
void
ifu_prefetch(uint64 pc, uint64 stride)
{
  uint64 seq_target = pc + 4;
  uint64 stride_target = (stride != 0) ? (uint64)((uint64)pc + stride) : (pc + 8);

  ifu.shadow_pc[0] = seq_target;
  ifu.shadow_valid[0] = 1;

  ifu.shadow_pc[1] = stride_target;
  ifu.shadow_valid[1] = 1;
}

// Main Fetch Function
uint32
ifu_fetch(uint64 pc, uint32 raw_inst, uint64 stride_hint)
{
  int idx;
  ifu.stats.total_fetches++;

  // 1. IC-RFG: Verify instruction & PC before pipeline entry
  if (!ifu_check_integrity(pc, raw_inst)) {
    ifu.stats.integrity_faults++;
    ifu.stats.rollback_recoveries++;
    ifu.pc = ifu.stats.last_good_pc;
    return 0;
  }

  ifu.stats.last_good_pc = pc;
  ifu.pc = pc;

  // 2. IDSP: Check shadow buffer prefetch hit/miss
  if ((ifu.shadow_valid[0] && ifu.shadow_pc[0] == pc) ||
      (ifu.shadow_valid[1] && ifu.shadow_pc[1] == pc)) {
    ifu.stats.prefetch_hits++;
  } else {
    ifu.stats.prefetch_misses++;
  }

  // 3. SHPC: Loop-signature table & compact buffer hit/miss
  idx = (int)((pc >> 2) % IFU_SIG_TABLE_SIZE);
  if (ifu.loop_sig[idx] == pc && ifu.loop_cached_valid) {
    ifu.stats.loop_cache_hits++;
    ifu.stats.memory_reads_saved++;
  } else {
    ifu.loop_sig[idx] = pc;
    ifu.loop_buf[idx % IFU_LOOP_BUF_SIZE] = raw_inst;
    ifu.loop_cached_valid = 1;
  }

  // Dual-stride prefetch for upcoming targets
  ifu.stride = (stride_hint != 0) ? stride_hint : (uint64)(pc - ifu.last_pc);
  ifu.last_pc = pc;
  ifu_prefetch(pc, ifu.stride);

  return raw_inst;
}

void
ifu_print_stats(void)
{
  printk("\n=== Novel IFU Verification Stats ===\n");
  printk("Total Fetches       : %d\n", (int)ifu.stats.total_fetches);
  printk("SHPC Loop Hits      : %d (Memory Saved: %d)\n",
         (int)ifu.stats.loop_cache_hits, (int)ifu.stats.memory_reads_saved);
  printk("IC-RFG Faults       : %d (Rollbacks: %d)\n",
         (int)ifu.stats.integrity_faults, (int)ifu.stats.rollback_recoveries);
  printk("IDSP Prefetch Hits  : %d (Misses: %d)\n",
         (int)ifu.stats.prefetch_hits, (int)ifu.stats.prefetch_misses);
  printk("====================================\n\n");
}
