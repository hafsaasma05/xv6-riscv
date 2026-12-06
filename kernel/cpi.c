#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "cpi.h"

static int inst_count = 0;
static int raw_count = 0;
static int load_use_count = 0;
static int stalls = 0;
static int stages = 5;
static int forwarding = 1;

static void copy_str(char *dst, const char *src, int n) {
  int i = 0;
  while (i < n - 1 && src[i] != '\0') {
    dst[i] = src[i];
    i++;
  }
  dst[i] = '\0';
}

void cpi_reset(void) {
  inst_count = 0;
  raw_count = 0;
  load_use_count = 0;
  stalls = 0;
}

/* 3. Live Mode Switcher: 5-stage vs 7-stage & forwarding ON/OFF */
void cpi_set_mode(int new_stages, int new_forwarding) {
  stages = (new_stages == 7) ? 7 : 5;
  forwarding = (new_forwarding != 0) ? 1 : 0;
}

/* 1. Data Hazard Tracker: RAW dependencies & load-use stall cycles */
void cpi_record_inst(int is_load, int raw_dep, int load_use_dep) {
  inst_count++;
  if (raw_dep) {
    raw_count++;
    if (!forwarding) {
      stalls += 2;
    }
  }
  if (load_use_dep) {
    load_use_count++;
    stalls += forwarding ? 1 : 2;
  }
  if (stages == 7 && is_load && load_use_dep) {
    stalls += 1;
  }
}

/* 2. CPI Alert System: flags CPI > 1.40 (140 in x100) & bottleneck */
struct cpi_stats cpi_analyze(void) {
  struct cpi_stats s;
  int base_cycles = inst_count + (stages == 7 ? 2 : 1);
  int total_cycles = base_cycles + stalls;

  s.total_insts = inst_count;
  s.raw_hazards = raw_count;
  s.load_use_stalls = load_use_count;
  s.pipeline_stages = stages;
  s.forwarding_on = forwarding;
  s.cpi_x100 = (inst_count > 0) ? ((total_cycles * 100) / inst_count) : 100;
  s.alert_triggered = (s.cpi_x100 > 140) ? 1 : 0;

  if (!s.alert_triggered) {
    copy_str(s.bottleneck, "NONE (Normal CPI)", sizeof(s.bottleneck));
  } else if (load_use_count >= raw_count) {
    copy_str(s.bottleneck, "LOAD-USE STALLS", sizeof(s.bottleneck));
  } else if (!forwarding) {
    copy_str(s.bottleneck, "RAW WITHOUT FORWARDING", sizeof(s.bottleneck));
  } else {
    copy_str(s.bottleneck, "DEEP PIPELINE / RAW", sizeof(s.bottleneck));
  }
  return s;
}

void cpi_run_demo(void) {
  struct cpi_stats r1, r2;

  cpi_reset();
  cpi_set_mode(5, 1);
  cpi_record_inst(0, 0, 0);
  cpi_record_inst(1, 1, 0);
  cpi_record_inst(0, 1, 1);
  cpi_record_inst(0, 0, 0);
  r1 = cpi_analyze();
  printf("[CPI Demo - 5-Stage FWD ON] Insts=%d RAW=%d LoadUse=%d CPI=%d.%d Alert=%d Bottleneck=%s\n",
         r1.total_insts, r1.raw_hazards, r1.load_use_stalls,
         r1.cpi_x100 / 100, r1.cpi_x100 % 100, r1.alert_triggered, r1.bottleneck);

  cpi_reset();
  cpi_set_mode(7, 0);
  cpi_record_inst(0, 1, 0);
  cpi_record_inst(1, 1, 1);
  cpi_record_inst(0, 1, 1);
  r2 = cpi_analyze();
  printf("[CPI Demo - 7-Stage FWD OFF] Insts=%d RAW=%d LoadUse=%d CPI=%d.%d Alert=%d Bottleneck=%s\n",
         r2.total_insts, r2.raw_hazards, r2.load_use_stalls,
         r2.cpi_x100 / 100, r2.cpi_x100 % 100, r2.alert_triggered, r2.bottleneck);
}
