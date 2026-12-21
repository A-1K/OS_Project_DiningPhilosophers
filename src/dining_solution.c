/*
 * dining_solution.c - Dining Philosophers WITH the waiter.
 * Only 4 philosophers may try to pick up forks at the same time (the waiter
 * semaphore starts at 4), so a circle of waiting can never form.
 */
#include "dining_common.h"

int main(void)
{
	return run_simulation(1);	/* mode 1 = waiter ON */
}
