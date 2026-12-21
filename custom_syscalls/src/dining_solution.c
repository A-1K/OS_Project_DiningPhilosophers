// dining_solution.c - dining philosophers with the waiter.
// the waiter semaphore starts at 4, so at most 4 philosophers go for forks at the same time
// and a full circle of waiting can never form
#include "dining_common.h"

int main(void)
{
	return run_simulation(1);	// mode 1 = waiter on
}
