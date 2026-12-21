# Dining Philosophers with system calls

CS311 Operating Systems, Project 3, Fall 2026, GIKI
Abdul Kabeer (2024288) and Jaffer Khan (2024417). Instructor: Ms. Safia Baloch.

**Please check `custom_syscalls/`.** That is our submission. We added three new system calls (549, 550 and 551) to our own Linux kernel and wrote two programs that use them.

`backup_wsl_version/` is the same problem done with normal threads and semaphores. It runs on any Linux or WSL and does not need our kernel.

The report is `report/OS_Project_Report.pdf`.

## The problem

Five philosophers sit at a round table with five forks, one between each pair. To eat, a philosopher needs the fork on the left and the fork on the right. If all five grab their left fork at the same moment, each one waits for a right fork that a neighbour is holding, and nobody ever eats. That is a deadlock.

Both folders have the same two programs:

| Program | What happens |
| --- | --- |
| `dining_naive` | no waiter, so it can deadlock. After 3 seconds without a meal it prints `DEADLOCK` and exits with code 2 |
| `dining_solution` | a waiter lets only 4 philosophers go for forks at once, so a full circle of waiting can't form. Everybody eats 5 times and the exit code is 0 |

## What is in the repo

```
custom_syscalls/        main submission
    kernel/             the kernel code for system calls 549-551 and Jaffer's build notes
    src/                the two programs
    outputs/            output of the run on our custom kernel
    docs/               flow diagram
    Makefile
backup_wsl_version/     no custom kernel needed
    src/
    outputs/
    run_checks.sh       runs all the tests in one go
    Makefile
report/                 OS_Project_Report.pdf
```

Each folder has its own README with the commands to run it.
