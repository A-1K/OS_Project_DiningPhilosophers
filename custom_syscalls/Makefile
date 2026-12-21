CC     = gcc
CFLAGS = -Wall -Wextra -pthread -O0 -g

# make         builds both programs (they only run on our custom kernel)
# make clean   deletes them

all: dining_naive dining_solution

dining_naive: src/dining_naive.c src/dining_common.h src/dp_syscalls.h
	$(CC) $(CFLAGS) $< -o $@

dining_solution: src/dining_solution.c src/dining_common.h src/dp_syscalls.h
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f dining_naive dining_solution

.PHONY: all clean
