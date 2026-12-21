# backup_wsl_version

This is the same dining philosophers problem, done with normal POSIX threads and semaphores. It runs on any Linux or on WSL and needs no custom kernel.

The three calls `dp_init`, `dp_pickup` and `dp_putdown` are plain C functions here (`src/dp_api.h`). When a semaphore is busy, the C library puts the thread to sleep with the `futex` system call, and `strace` shows it.

## How to run it

```bash
sudo apt update && sudo apt install -y build-essential strace
make
./dining_naive          # deadlocks, exit code 2
echo $?
./dining_solution       # everybody eats 5 times, exit code 0
echo $?
```

To run every test in one go:

```bash
bash run_checks.sh
```

It builds both programs, runs the checks and saves the results in `outputs/wsl_run/`. On Abdul's WSL it printed `8 passed, 0 failed`.

Looking at the system calls by hand:

```bash
strace -f -c ./dining_solution > /dev/null       # table of system calls, clone3 should be 5
strace -f -e trace=clone3,futex ./dining_naive   # five clone3, then the futex waits where it gets stuck
```

To see that every philosopher is its own thread, start `./dining_naive` and, within 3 seconds, run this in a second terminal. It lists 6 lines, the main thread and the five philosophers:

```bash
ps -L -o pid,lwp,nlwp,comm -C dining_naive
```

`strace -c` does not list `exit_group` because that call never returns. You can see it in plain `strace ./dining_solution`.

Exit codes: 0 = all good, 2 = deadlock, 3 = two neighbours ate together.

## Files

| Path | What it is |
| --- | --- |
| `src/dp_api.h` | the three calls, done with semaphores |
| `src/dining_common.h` | the philosopher threads, the neighbour check and the deadlock watcher |
| `src/dining_naive.c`, `src/dining_solution.c` | `main()` without and with the waiter |
| `run_checks.sh` | runs all the tests and saves the results |
| `outputs/wsl_run/` | the results from Abdul's WSL run |
| `outputs/` (the other files) | earlier sample runs and strace output |
