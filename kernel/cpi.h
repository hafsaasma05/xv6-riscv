#ifndef CPI_H
#define CPI_H

#define OP_ALU    1
#define OP_LOAD   2
#define OP_STORE  3
#define OP_BRANCH 4

struct cpi_stats {
  uint64 total_inst;
  uint64 total_cycles;
  uint64 raw_stalls;
  uint64 load_use_stalls;
  uint64 branch_stalls;
  int forwarding_enabled;
  int pipeline_stages;
  int alert_triggered;
};

void cpi_init(void);
void cpi_record_inst(int op, int dest, int src1, int src2);
void cpi_set_mode(int fwd, int stages);
void cpi_reset(void);
void cpi_get_stats(struct cpi_stats *out);

#endif
