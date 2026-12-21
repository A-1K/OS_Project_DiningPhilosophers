// dining_naive.c - dining philosophers without the waiter.
// meant to deadlock: everybody takes the left fork, pauses, then waits for the right one
#include "dining_common.h"

int main(void)
{
	return run_simulation(0);	// mode 0 = no waiter
}
