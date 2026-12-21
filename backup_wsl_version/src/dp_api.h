/*
 * dp_api.h - the three calls our philosophers use.
 *
 *   dp_init(mode)    mode 0 = no waiter (naive), mode 1 = waiter (fixed)
 *   dp_pickup(id)    philosopher id picks up its left fork, then its right fork
 *   dp_putdown(id)   philosopher id puts both forks back
 *
 * MAIN VERSION (make):  runs on any Linux, including WSL.
 *   Forks and the waiter are POSIX semaphores. When a semaphore is not
 *   available, the C library asks the kernel to put the thread to sleep with
 *   the futex() system call, and sem_post() wakes it up again.
 *   You can see this with strace (see README.md).
 *
 * OPTIONAL KERNEL VERSION (make kernel):  defines KERNEL_SYSCALLS.
 *   The same three calls are real system calls (549-551) that we added to a
 *   custom Linux kernel, like in Assignment 1. Only needed if you built it.
 *
 * Both versions return -1 on error and set errno, like every system call.
 */
#ifndef DP_API_H
#define DP_API_H

#define N_PHIL 5

#ifndef KERNEL_SYSCALLS

#include <semaphore.h>
#include <unistd.h>
#include <errno.h>

static sem_t fork_sem[N_PHIL];	/* one semaphore per fork, 1 = free */
static sem_t waiter;		/* the waiter: lets only 4 philosophers in */
static int use_waiter;		/* 0 = naive, 1 = waiter */

/* dp_init: put all forks on the table and set up the waiter. */
static long dp_init(int mode)
{
	for (int i = 0; i < N_PHIL; i++)
		if (sem_init(&fork_sem[i], 0, 1) == -1)
			return -1;
	if (sem_init(&waiter, 0, N_PHIL - 1) == -1)	/* 4 seats */
		return -1;
	use_waiter = (mode != 0);
	return 0;
}

/* dp_pickup: left fork first, then right fork. Sleeps while a fork is busy. */
static long dp_pickup(int id)
{
	int left = id, right = (id + 1) % N_PHIL;

	if (id < 0 || id >= N_PHIL) { errno = EINVAL; return -1; }

	if (use_waiter && sem_wait(&waiter) == -1)	/* ask the waiter for a seat */
		return -1;
	if (sem_wait(&fork_sem[left]) == -1)		/* take left fork */
		return -1;
	usleep(100000);	/* 100 ms pause: gives the others time to grab their left fork */
	if (sem_wait(&fork_sem[right]) == -1)		/* take right fork */
		return -1;
	return 0;
}

/* dp_putdown: give back both forks, then the seat. */
static long dp_putdown(int id)
{
	if (id < 0 || id >= N_PHIL) { errno = EINVAL; return -1; }

	if (sem_post(&fork_sem[id]) == -1) return -1;
	if (sem_post(&fork_sem[(id + 1) % N_PHIL]) == -1) return -1;
	if (use_waiter && sem_post(&waiter) == -1) return -1;
	return 0;
}

#else /* KERNEL_SYSCALLS: real system calls into the custom kernel */

#include <unistd.h>
#include <sys/syscall.h>

#define SYS_dp_init	549	/* must match syscall_64.tbl */
#define SYS_dp_pickup	550
#define SYS_dp_putdown	551

static long dp_init(int mode)   { return syscall(SYS_dp_init, mode); }
static long dp_pickup(int id)   { return syscall(SYS_dp_pickup, id); }
static long dp_putdown(int id)  { return syscall(SYS_dp_putdown, id); }

#endif /* KERNEL_SYSCALLS */
#endif /* DP_API_H */
