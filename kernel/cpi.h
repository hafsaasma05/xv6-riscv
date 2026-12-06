#ifndef CPI_ANALYZER_H
#define CPI_ANALYZER_H

struct cpi_stats {
  int total_insts;
  int raw_hazards;
  int load_use_stalls;
  int pipeline_stages;
  int forwarding_on;
  int cpi_x100;
  int alert_triggered;
  char bottleneck[32];
};

void cpi_reset(void);
void cpi_set_mode(int stages, int forwarding);
void cpi_record_inst(int is_load, int raw_dep, int load_use_dep);
struct cpi_stats cpi_analyze(void);
void cpi_run_demo(void);

#endif
