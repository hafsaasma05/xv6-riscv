#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "defs.h"
#include "sysmgmt.h"
struct proc_rate_state { int pid; int calls; int errs; };
static struct spinlock lock;
static struct proc_rate_state procs[SYSMGMT_MAX_PROCS];
static struct syscall_trace_entry ring[SYSMGMT_RING_SIZE];
static int rhead = 0, rcount = 0;
void sysmgmt_init(void) { initlock(&lock, "sysmgmt"); for(int i = 0; i < SYSMGMT_MAX_PROCS; i++) procs[i].pid = -1; }
static struct proc_rate_state* get_proc(int pid) { int slot = 0; for(int i = 0; i < SYSMGMT_MAX_PROCS; i++) { if(procs[i].pid == pid) return &procs[i]; if(procs[i].pid == -1 && slot == 0) slot = i; } procs[slot].pid = pid; procs[slot].calls = 0; procs[slot].errs = 0; return &procs[slot]; }
int sysmgmt_pre_check(int num, int pid, uint64 ptr, uint64 len) { acquire(&lock); if(num <= 0 || num > 64 || len > (1024 * 1024) || (len > 0 && ptr == 0)) { release(&lock); return -1; } struct proc_rate_state *p = get_proc(pid); p->calls++; int lim = (p->errs >= SYSMGMT_ANOMALY_ERRS) ? (SYSMGMT_BURST_LIMIT / 2) : SYSMGMT_BURST_LIMIT; if(p->calls > lim) { release(&lock); return -1; } release(&lock); return 0; }
void sysmgmt_record_result(int num, int pid, int status) { acquire(&lock); struct proc_rate_state *p = get_proc(pid); int prev = (rhead - 1 + SYSMGMT_RING_SIZE) % SYSMGMT_RING_SIZE; int rep = (rcount > 0 && ring[prev].syscall_num == num && ring[prev].pid == pid) ? ring[prev].count + 1 : 1; int anom = 0; if(status < 0) { p->errs++; if(p->errs >= SYSMGMT_ANOMALY_ERRS || rep >= SYSMGMT_ANOMALY_ERRS) anom = 1; } else p->errs = 0; ring[rhead] = (struct syscall_trace_entry){num, pid, status, rep, anom}; rhead = (rhead + 1) % SYSMGMT_RING_SIZE; if(rcount < SYSMGMT_RING_SIZE) rcount++; if(anom) printf("[SYSMGMT ANOMALY] pid=%d sys=%d rep=%d\n", pid, num, rep); release(&lock); }
void sysmgmt_dump_trace(void) { acquire(&lock); for(int i = 0; i < rcount; i++) printf("[%d] pid=%d sys=%d st=%d\n", i, ring[i].pid, ring[i].syscall_num, ring[i].status); release(&lock); }
