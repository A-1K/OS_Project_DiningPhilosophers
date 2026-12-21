// dp_syscalls.h - the three calls the philosophers use.
// each one is a system call we added to our own kernel (source in kernel/dining/dining.c)
//
//   dp_init(mode)    mode 0 = no waiter, mode 1 = waiter    -> system call 549
//   dp_pickup(id)    take the left fork, then the right one  -> system call 550
//   dp_putdown(id)   put both forks back                     -> system call 551
//
// like every system call they return -1 and set errno on an error.
// on a normal kernel these numbers don't exist and you get "Function not implemented"
#ifndef DP_SYSCALLS_H
#define DP_SYSCALLS_H

#include <unistd.h>
#include <sys/syscall.h>

#define N_PHIL 5

#define SYS_dp_init	549	// same numbers as in syscall_64.tbl
#define SYS_dp_pickup	550
#define SYS_dp_putdown	551

static long dp_init(int mode)   { return syscall(SYS_dp_init, mode); }
static long dp_pickup(int id)   { return syscall(SYS_dp_pickup, id); }
static long dp_putdown(int id)  { return syscall(SYS_dp_putdown, id); }

#endif
