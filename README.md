# Dining Philosophers (CS311 Operating Systems, Project 3)

Team: Abdul Kabeer (2024288) and Jaffer Khan (2024417)
Instructor: Ms. Safia Baloch, GIKI, Fall 2026

Five philosophers sit at a round table with five forks, one between each pair. To eat, a philosopher needs both the fork on their left and the fork on their right. If everybody grabs the left fork at the same time, everybody waits for a right fork that never comes. That is a deadlock.

This repo has two programs that show it:

| Program | What happens |
| --- | --- |
| `dining_naive` | No waiter. All five take their left fork and the program deadlocks. After 3 seconds it prints `DEADLOCK` and exits with code 2 |
| `dining_solution` | A waiter lets only 4 philosophers try for forks at once. A full circle of waiting can never form, so everyone eats 5 times and the program exits with code 0 |

## The unique function

`dp_pickup(id)` plus the waiter semaphore. The waiter starts at 4, one less than the number of philosophers, and a philosopher must get a seat before touching any fork. With 5 forks and at most 4 people holding forks, one fork is always free, so somebody can always finish eating.

The three calls everything is built on:

| Call | What it does | Kernel build |
| --- | --- | --- |
| `dp_init(mode)` | Put all forks on the table. Mode 0 = no waiter, mode 1 = waiter | system call 549 |
| `dp_pickup(id)` | Take a seat (if the waiter is on), then the left fork, then the right fork. Sleeps while a fork is busy | system call 550 |
| `dp_putdown(id)` | Put both forks back, then give the seat back | system call 551 |

## Two ways to build it

**Main version (Linux or WSL).** The three calls use POSIX threads and semaphores. When a semaphore is busy, the C library asks the kernel to put the thread to sleep with the `futex` system call. Each philosopher is a real kernel thread (`pthread_create` calls `clone3`).

**Custom kernel version (optional, preferred by the instructor).** The same three calls are real system calls that we added to our own Linux kernel, in the same way as Assignment 1. The steps are in `kernel/INSTALL_STEPS.txt`.

## Commands to run (Ubuntu or WSL)

The quick way: one script builds everything, runs every check below and saves the results in `outputs/wsl_run/`.

```bash
bash run_checks.sh
```

The same steps by hand:

```bash
sudo apt update && sudo apt install -y build-essential strace
make

./dining_naive          # deadlocks, exit code 2
echo $?
./dining_solution       # finishes, exit code 0
echo $?
```

Check the system calls:

```bash
strace -f -c ./dining_solution > /dev/null       # table of system calls, clone3 should be 5
strace -f -e trace=clone3,futex ./dining_naive   # five clone3 and the futex waits where it gets stuck
```

Check that every philosopher is its own kernel thread. Start `./dining_naive`, and within 3 seconds run this in a second terminal:

```bash
ps -L -o pid,lwp,nlwp,comm -C dining_naive       # 6 lines: main plus 5 philosophers
```

Note: `strace -c` does not list `exit_group` because that call never returns. You can see it in plain `strace ./dining_solution`.

### Custom kernel version

Only after the custom kernel is built and booted (see `kernel/INSTALL_STEPS.txt`):

```bash
make kernel
./dining_naive_kernel
./dining_solution_kernel
dmesg | tail
```

On a normal kernel these programs print a clear error ("Function not implemented") and stop, because syscalls 549 to 551 do not exist there.

## Flow of functions and system calls

![flow diagram](docs/flow_diagram.png)

The same diagram as Mermaid source is in `docs/flow_diagram.mmd`:

```mermaid
flowchart TD
    subgraph MAIN["Main thread"]
        M1["main()<br/>start the clock"] --> M2["dp_init(mode)<br/>sem_init · kernel build: syscall 549"]
        M2 --> M3["pthread_create x 5<br/>system call: clone3"]
        M3 --> M4["Watch progress every 100 ms<br/>3 s with no meal = DEADLOCK"]
        M4 --> M5["pthread_join x 5<br/>futex wait"]
        M5 --> M6["Print summary, exit<br/>write, exit_group"]
    end
    subgraph PHIL["Philosopher thread (one of five)"]
        P1["THINKING<br/>clock_nanosleep 50-150 ms"] --> P2["HUNGRY: dp_pickup(id)<br/>waiter, left fork, right fork<br/>futex wait · kernel: 550"]
        P2 --> P3["EATING<br/>clock_nanosleep 100 ms"]
        P3 --> P4["dp_putdown(id)<br/>futex wake · kernel: 551"]
        P4 --> P5{"5 meals done?"}
        P5 -- no --> P1
        P5 -- yes --> P6["DONE<br/>thread returns"]
    end
    M3 -. "threads start" .-> P1
    P6 -. "threads end" .-> M5
    style P2 fill:#dbeafe,stroke:#2563eb,stroke-width:2px
```

## Files

| Path | What it is |
| --- | --- |
| `src/dp_api.h` | The three calls. Linux build uses semaphores, kernel build uses system calls 549 to 551 |
| `src/dining_common.h` | Philosopher thread, neighbour safety check, deadlock watcher |
| `src/dining_naive.c` | `main()` for the version without a waiter |
| `src/dining_solution.c` | `main()` for the version with a waiter |
| `kernel/dining/` | Kernel source for the three system calls |
| `kernel/INSTALL_STEPS.txt` | How to add the calls to the kernel, build, install and test |
| `run_checks.sh` | Runs the whole test checklist in one go and saves the results in `outputs/wsl_run/` |
| `outputs/` | Sample runs and strace results |
| `docs/` | Flow diagram |

## How we check that it is correct

Each philosopher, right after getting both forks, checks whether a neighbour is eating at the same moment. The program counts those cases and prints `Neighbours eating together: 0 times` at the end. Exit codes: 0 = all good, 2 = deadlock, 3 = two neighbours ate together.
