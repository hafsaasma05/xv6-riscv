#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if(cpuid() == 0){
    consoleinit();
    printkinit();
    printk("\n");
    printk("xv6 kernel is booting\n");
    printk("\n");
    kinit();         // physical page allocator
    ifu_init();      // initialize Novel Instruction Fetching Unit (IFU)
    ifu_fetch(0x80000000ULL, 0x00000013U, 4ULL); // Normal fetch
    ifu_fetch(0x80000004ULL, 0x00000013U, 4ULL); // IDSP prefetch hit
    ifu_fetch(0x80000000ULL, 0x00000013U, 4ULL); // SHPC loop hit
    ifu_fetch(0x80000008ULL, 0x00000000U, 4ULL); // IC-RFG fault & rollback
    ifu_print_stats();
    kvminit();       // create kernel page table
    kvminithart();   // turn on paging
    procinit();      // process table
    trapinit();      // trap vectors
    trapinithart();  // install kernel trap vector
    plicinit();      // set up interrupt controller
    plicinithart();  // ask PLIC for device interrupts
    binit();         // buffer cache
    iinit();         // inode table
    fileinit();      // file table
    virtio_disk_init(); // emulated hard disk
    userinit();      // first user process
    __sync_synchronize();
    started = 1;
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    printk("hart %d starting\n", cpuid());
    kvminithart();   // turn on paging
    trapinithart();  // install kernel trap vector
    plicinithart();  // ask PLIC for device interrupts
  }

  scheduler();
}
