# Pipeline CPI Analyzer (`exec_arch_mod`)

Modified `xv6-riscv` kernel module for Computer Architecture coursework.

## Key Features
1. **Data Hazard Tracker:** Detects RAW dependencies and load-use hazard stall cycles.
2. **CPI Alert System:** Flags CPI threshold crossings (>1.40) and classifies pipeline bottlenecks.
3. **Live Mode Switcher:** Runtime configuration for forwarding ON/OFF and 5-stage vs. 7-stage pipeline simulation.

## Modified / Added Files
- `kernel/cpi.h`
- `kernel/cpi.c`
- `kernel/defs.h`
- `kernel/main.c`
- `Makefile`
