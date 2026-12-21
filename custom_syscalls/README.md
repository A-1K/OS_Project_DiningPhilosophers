# custom_syscalls (the main submission)

The philosophers are normal threads in a C program. The forks and the waiter are kernel semaphores, and the programs reach them through three system calls that we added to our own Linux kernel.

| Number | Call | What it does |
| --- | --- | --- |
| 549 | `dp_init(mode)` | puts 5 forks on the table. mode 0 = no waiter, mode 1 = waiter with 4 seats |
| 550 | `dp_pickup(id)` | gets a seat (waiter mode only), then takes the left fork, then the right fork. Sleeps in the kernel while something is busy |
| 551 | `dp_putdown(id)` | puts both forks back, then gives the seat back |

The `dp` in the names stands for dining philosophers.

## The unique function

`dp_pickup` (system call 550). Before a philosopher touches a fork it has to get a seat from the waiter. The waiter is a semaphore that starts at 4, one less than the number of philosophers. With 5 forks and at most 4 philosophers holding forks, one fork is always free, so somebody can always finish eating and the circle of waiting never closes.

## How to run it

1. Build and boot our kernel. The changes are three small edits, written down in `kernel/INSTALL_STEPS.txt`. We used Linux 7.2.9, release `7.2.92024417`.
2. In this folder:

```bash
make
./dining_naive          # deadlocks, prints DEADLOCK after 3 seconds, exit code 2
echo $?
./dining_solution       # everybody eats 5 times, exit code 0
echo $?
sudo dmesg | grep dining    # one "init done" line from the kernel for every start
```

`dining_naive` does not deadlock on every run because it depends on how the threads happen to be timed. In the ten runs saved in `outputs/ten_runs_kernel.txt` it deadlocked 7 times and finished 3 times, and in an earlier set of ten (see `kernel/INSTALL_STEPS.txt`) it deadlocked 8 times. `dining_solution` finished in all 10 runs of the saved set.

On a normal kernel the programs print `Function not implemented` and stop with exit code 1, because system calls 549 to 551 don't exist there.

Exit codes: 0 = all good, 1 = set-up failed (for example the system calls are missing), 2 = deadlock, 3 = two neighbours ate together.

## Flow of function calls and system calls

![flow diagram](docs/flow_diagram.png)

## Files

| Path | What it is |
| --- | --- |
| `kernel/dining/dining.c` | the three system calls (kernel code) |
| `kernel/dining/Makefile` | one line, so the kernel build picks up `dining.c` |
| `kernel/INSTALL_STEPS.txt` | what Jaffer changed in the kernel source, and how it went |
| `src/dp_syscalls.h` | `dp_init`, `dp_pickup`, `dp_putdown` as calls to 549, 550, 551 |
| `src/dining_common.h` | the philosopher threads, the neighbour check and the deadlock watcher |
| `src/dining_naive.c` | `main()` without the waiter |
| `src/dining_solution.c` | `main()` with the waiter |
| `outputs/kernel_run.txt` | one run of each program on our custom kernel |
| `outputs/ten_runs_kernel.txt` | the exit codes of 10 runs of each program on our custom kernel |
| `docs/` | the flow diagram (`flow_diagram.svg` is the source, `flow_diagram.png` is the picture) |

## How the program checks itself

Right after a philosopher gets both forks, it marks itself as eating and looks at whether a neighbour is marked too. The program counts those cases and prints `Neighbours eating together: 0 times` at the end.
