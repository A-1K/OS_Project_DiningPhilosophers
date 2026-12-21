CC     = gcc
CFLAGS = -Wall -Wextra -pthread -O0 -g

# make          -> main version: POSIX threads + semaphores (Linux / WSL)
# make kernel   -> optional: uses our custom kernel syscalls 549-551
# make clean    -> delete the programs

all: dining_naive dining_solution

dining_naive: src/dining_naive.c src/dining_common.h src/dp_api.h
	$(CC) $(CFLAGS) $< -o $@

dining_solution: src/dining_solution.c src/dining_common.h src/dp_api.h
	$(CC) $(CFLAGS) $< -o $@

kernel: dining_naive_kernel dining_solution_kernel

dining_naive_kernel: src/dining_naive.c src/dining_common.h src/dp_api.h
	$(CC) $(CFLAGS) -DKERNEL_SYSCALLS $< -o $@

dining_solution_kernel: src/dining_solution.c src/dining_common.h src/dp_api.h
	$(CC) $(CFLAGS) -DKERNEL_SYSCALLS $< -o $@

clean:
	rm -f dining_naive dining_solution dining_naive_kernel dining_solution_kernel

.PHONY: all kernel clean
