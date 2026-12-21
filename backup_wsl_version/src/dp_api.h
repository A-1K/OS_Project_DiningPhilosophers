// dp_api.h - the three calls the philosophers use, done with POSIX semaphores.
// this version runs on any Linux, also on WSL, with no custom kernel.
//
//   dp_init(mode)    mode 0 = no waiter, mode 1 = waiter
//   dp_pickup(id)    take the left fork, then the right one
//   dp_putdown(id)   put both forks back
//
// when a semaphore is busy, the C library puts the thread to sleep with the futex
// system call, and sem_post wakes it up again. strace shows this (see README.md).
// return -1 and set errno on an error, like a system call does.
#ifndef DP_API_H
#define DP_API_H

#include <semaphore.h>
#include <unistd.h>
#include <errno.h>

#define N_PHIL 5

static sem_t fork_sem[N_PHIL];	// one semaphore per fork, 1 = free
static sem_t waiter;		// the waiter: lets only 4 philosophers in
static int use_waiter;		// 0 = naive, 1 = waiter

// put all forks on the table and set up the waiter
static long dp_init(int mode)
{
	for (int i = 0; i < N_PHIL; i++)
		if (sem_init(&fork_sem[i], 0, 1) == -1)
			return -1;
	if (sem_init(&waiter, 0, N_PHIL - 1) == -1)	// 4 seats
		return -1;
	use_waiter = (mode != 0);
	return 0;
}

// left fork first, then right fork. sleeps while a fork is busy
static long dp_pickup(int id)
{
	int left = id, right = (id + 1) % N_PHIL;

	if (id < 0 || id >= N_PHIL) { errno = EINVAL; return -1; }

	if (use_waiter && sem_wait(&waiter) == -1)	// ask the waiter for a seat
		return -1;
	if (sem_wait(&fork_sem[left]) == -1)		// take left fork
		return -1;
	usleep(100000);	// 100 ms pause, so the others can grab their left fork too
	if (sem_wait(&fork_sem[right]) == -1)		// take right fork
		return -1;
	return 0;
}

// give back both forks, then the seat
static long dp_putdown(int id)
{
	if (id < 0 || id >= N_PHIL) { errno = EINVAL; return -1; }

	if (sem_post(&fork_sem[id]) == -1) return -1;
	if (sem_post(&fork_sem[(id + 1) % N_PHIL]) == -1) return -1;
	if (use_waiter && sem_post(&waiter) == -1) return -1;
	return 0;
}

#endif
