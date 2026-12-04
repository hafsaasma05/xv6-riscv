#ifndef SYSMGMT_H
#define SYSMGMT_H

#define SYSMGMT_MAX_PROCS     64
#define SYSMGMT_BURST_LIMIT   120
#define SYSMGMT_RING_SIZE     64
#define SYSMGMT_ANOMALY_ERRS  5

struct syscall_trace_entry {
int syscall_num;
int pid;
int status;
int count;
int anomaly_flag;
};

void sysmgmt_init(void);
int  sysmgmt_pre_check(int syscall_num, int pid, uint64 arg_ptr, uint64 arg_len);
void sysmgmt_record_result(int syscall_num, int pid, int status);
void sysmgmt_dump_trace(void);

#endif
