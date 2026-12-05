#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "defs.h"
#include "cpi.h"

struct spinlock cpi_lock;
struct cpi_stats stats;

static int prev1_dest = -1, prev1_op = 0;
static int prev2_dest = -1;

void
cpi_init(void)
{
  initlock(&cpi_lock, "cpi_lock");
  stats.forwarding_enabled = 1;
  stats.pipeline_stages = 5;
  cpi_reset();
  printf("cpi_analyzer: module initialized (5-stage, forwarding ON)\n");
}

void
cpi_reset(void)
{
  acquire(&cpi_lock);
  stats.total_inst = 0;
  stats.total_cycles = 0;
  stats.raw_stalls = 0;
  stats.load_use_stalls = 0;
  stats.branch_stalls = 0;
  stats.alert_triggered = 0;
  prev1_dest = -1;
  prev1_op = 0;
  prev2_dest = -1;
  release(&cpi_lock);
}

void
cpi_set_mode(int fwd, int stages)
{
  acquire(&cpi_lock);
  stats.forwarding_enabled = (fwd != 0) ? 1 : 0;
  stats.pipeline_stages = (stages == 7) ? 7 : 5;
  printf("cpi_analyzer: mode switched -> forwarding=%d, stages=%d\n",
         stats.forwarding_enabled, stats.pipeline_stages);
  release(&cpi_lock);
}

void
cpi_record_inst(int op, int dest, int src1, int src2)
{
  acquire(&cpi_lock);

  stats.total_inst++;
  stats.total_cycles += 1;

  int has_dep1 = (prev1_dest > 0) && (prev1_dest == src1 || prev1_dest == src2);
  int has_dep2 = (prev2_dest > 0) && (prev2_dest == src1 || prev2_dest == src2);

  if (has_dep1) {
    if (stats.forwarding_enabled) {
      if (prev1_op == OP_LOAD) {
        stats.load_use_stalls += 1;
        stats.total_cycles += 1;
      }
    } else {
      stats.raw_stalls += 2;
      stats.total_cycles += 2;
    }
  } else if (has_dep2 && !stats.forwarding_enabled) {
    stats.raw_stalls += 1;
    stats.total_cycles += 1;
  }

  if (op == OP_BRANCH) {
    int b_stall = (stats.pipeline_stages == 7) ? 2 : 1;
    stats.branch_stalls += b_stall;
    stats.total_cycles += b_stall;
  }

  prev2_dest = prev1_dest;
  prev1_dest = dest;
  prev1_op = op;

  if (stats.total_inst >= 5) {
    uint64 scaled_cpi = (stats.total_cycles * 100) / stats.total_inst;
    if (scaled_cpi > 140 && stats.alert_triggered == 0) {
      stats.alert_triggered = 1;
      printf("[CPI ALERT] High CPI (%d.%d)! ",
             (int)(scaled_cpi / 100), (int)(scaled_cpi % 100));
      if (stats.load_use_stalls + stats.raw_stalls >= stats.branch_stalls)
        printf("Bottleneck: Data/Memory Hazard Stalls\n");
      else
        printf("Bottleneck: Control/Branch Stalls\n");
    }
  }

  release(&cpi_lock);
}

void
cpi_get_stats(struct cpi_stats *out)
{
  acquire(&cpi_lock);
  *out = stats;
  release(&cpi_lock);
}

void
cpi_run_demo(void)
{
  struct cpi_stats st;

  // TEST 1: 5-Stage Pipeline + Forwarding ON
  cpi_reset();
  cpi_set_mode(1, 5);
  cpi_record_inst(OP_ALU,    1, 2, 3);
  cpi_record_inst(OP_ALU,    4, 1, 5);
  cpi_record_inst(OP_LOAD,   6, 4, 0);
  cpi_record_inst(OP_ALU,    7, 6, 2); // Load-Use hazard on R6
  cpi_record_inst(OP_STORE,  0, 7, 1);
  cpi_record_inst(OP_BRANCH, 0, 7, 0);
  cpi_record_inst(OP_ALU,    8, 2, 3);
  cpi_record_inst(OP_ALU,    9, 8, 1);

  cpi_get_stats(&st);
  int cpi1 = (int)((st.total_cycles * 100) / st.total_inst);
  printf("=== CPI ANALYZER: TEST 1 (5-Stage, Forwarding ON) ===\n");
  printf("Inst: %d | Cycles: %d | RAW Stalls: %d | Load-Use: %d | Branch: %d | CPI: %d.%d\n",
         (int)st.total_inst, (int)st.total_cycles, (int)st.raw_stalls,
         (int)st.load_use_stalls, (int)st.branch_stalls, cpi1 / 100, cpi1 % 100);

  // TEST 2: Live Mode Switcher -> 7-Stage Pipeline + Forwarding OFF
  cpi_reset();
  cpi_set_mode(0, 7);
  cpi_record_inst(OP_ALU,    1, 2, 3);
  cpi_record_inst(OP_ALU,    4, 1, 5); // RAW hazard on R1
  cpi_record_inst(OP_LOAD,   6, 4, 0); // RAW hazard on R4
  cpi_record_inst(OP_ALU,    7, 6, 2); // RAW hazard on R6
  cpi_record_inst(OP_STORE,  0, 7, 1);
  cpi_record_inst(OP_BRANCH, 0, 7, 0);
  cpi_record_inst(OP_ALU,    8, 2, 3);
  cpi_record_inst(OP_ALU,    9, 8, 1); // RAW hazard on R8

  cpi_get_stats(&st);
  int cpi2 = (int)((st.total_cycles * 100) / st.total_inst);
  printf("=== CPI ANALYZER: TEST 2 (7-Stage, Forwarding OFF) ===\n");
  printf("Inst: %d | Cycles: %d | RAW Stalls: %d | Load-Use: %d | Branch: %d | CPI: %d.%d\n",
         (int)st.total_inst, (int)st.total_cycles, (int)st.raw_stalls,
         (int)st.load_use_stalls, (int)st.branch_stalls, cpi2 / 100, cpi2 % 100);
}
