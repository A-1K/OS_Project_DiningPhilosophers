/*
 * dining_naive.c - Dining Philosophers WITHOUT the waiter.
 * This version is meant to deadlock. Every philosopher picks up the left fork,
 * pauses, then waits for the right fork that its neighbour is holding.
 */
#include "dining_common.h"

int main(void)
{
	return run_simulation(0);	/* mode 0 = no waiter */
}
