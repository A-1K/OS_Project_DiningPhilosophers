/*
 * dining_common.h - the philosopher threads and the main loop.
 * Shared by dining_naive.c (mode 0) and dining_solution.c (mode 1).
 */
#ifndef DINING_COMMON_H
#define DINING_COMMON_H

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include "dp_api.h"

#define MEALS 5			/* every philosopher eats this many times */
#define DEADLOCK_SECONDS 3	/* no meal for this long = deadlock */

static struct timespec start_time;
static int eating[N_PHIL];		/* 1 while philosopher i is eating */
static int meals_eaten[N_PHIL];		/* meals finished by philosopher i */
static int total_meals;			/* all meals together (for deadlock check) */
static int finished_threads;		/* philosophers that have finished */
static int violations;			/* times two neighbours ate together */

/* Print one line like:  [  1.234] Philosopher 2 is EATING */
static void say(int id, const char *state)
{
	struct timespec now;
	double t;

	clock_gettime(CLOCK_MONOTONIC, &now);
	t = (now.tv_sec - start_time.tv_sec) +
	    (now.tv_nsec - start_time.tv_nsec) / 1e9;
	printf("[%7.3f] Philosopher %d is %s\n", t, id, state);
	fflush(stdout);
}

/* Each philosopher thread: think, get hungry, pick up forks, eat, put down. */
static void *philosopher(void *arg)
{
	int id = (int)(long)arg;
	int left_neighbour = (id + N_PHIL - 1) % N_PHIL;
	int right_neighbour = (id + 1) % N_PHIL;
	unsigned int seed = id + 1;

	for (int meal = 0; meal < MEALS; meal++) {
		say(id, "THINKING");
		usleep(50000 + rand_r(&seed) % 100000);	/* think 50-150 ms */

		say(id, "HUNGRY");
		if (dp_pickup(id) == -1) {
			perror("dp_pickup (is the custom kernel running?)");
			exit(1);
		}

		/* Safety check: a neighbour must never eat at the same time. */
		__atomic_store_n(&eating[id], 1, __ATOMIC_SEQ_CST);
		if (__atomic_load_n(&eating[left_neighbour], __ATOMIC_SEQ_CST) ||
		    __atomic_load_n(&eating[right_neighbour], __ATOMIC_SEQ_CST)) {
			printf("ERROR: philosopher %d eats while a neighbour eats!\n", id);
			__atomic_add_fetch(&violations, 1, __ATOMIC_SEQ_CST);
		}

		say(id, "EATING");
		usleep(100000);					/* eat 100 ms */

		__atomic_store_n(&eating[id], 0, __ATOMIC_SEQ_CST);
		meals_eaten[id]++;
		__atomic_add_fetch(&total_meals, 1, __ATOMIC_SEQ_CST);

		if (dp_putdown(id) == -1) {
			perror("dp_putdown");
			exit(1);
		}
	}

	say(id, "DONE");
	__atomic_add_fetch(&finished_threads, 1, __ATOMIC_SEQ_CST);
	return NULL;
}

/* mode 0 = naive (no waiter), mode 1 = waiter. Returns the exit code. */
static int run_simulation(int mode)
{
	pthread_t thread[N_PHIL];
	int last_total = -1;
	int idle_ticks = 0;

	clock_gettime(CLOCK_MONOTONIC, &start_time);
	printf("Dining Philosophers: %d philosophers, %d meals each, waiter %s\n",
	       N_PHIL, MEALS, mode ? "ON" : "OFF");

	if (dp_init(mode) == -1) {
		perror("dp_init (is the custom kernel running?)");
		return 1;
	}

	for (long i = 0; i < N_PHIL; i++) {
		int err = pthread_create(&thread[i], NULL, philosopher, (void *)i);
		if (err != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(err));
			return 1;
		}
	}

	/* Main thread watches progress: if nobody eats for 3 s, it is a deadlock. */
	while (__atomic_load_n(&finished_threads, __ATOMIC_SEQ_CST) < N_PHIL) {
		usleep(100000);
		int now_total = __atomic_load_n(&total_meals, __ATOMIC_SEQ_CST);
		if (now_total != last_total) {
			last_total = now_total;
			idle_ticks = 0;
		} else if (++idle_ticks >= DEADLOCK_SECONDS * 10) {
			printf("\nDEADLOCK: nobody has eaten for %d seconds "
			       "(%d of %d meals done). Giving up.\n",
			       DEADLOCK_SECONDS, now_total, N_PHIL * MEALS);
			return 2;	/* exit code 2 = deadlock */
		}
	}

	for (int i = 0; i < N_PHIL; i++) {
		int err = pthread_join(thread[i], NULL);
		if (err != 0) {
			fprintf(stderr, "pthread_join: %s\n", strerror(err));
			return 1;
		}
	}

	printf("\nAll philosophers finished.\n");
	for (int i = 0; i < N_PHIL; i++)
		printf("  Philosopher %d ate %d times\n", i, meals_eaten[i]);
	printf("  Neighbours eating together: %d times\n", violations);
	return violations ? 3 : 0;
}

#endif /* DINING_COMMON_H */
