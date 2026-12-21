// Dining Philosophers as three system calls (549, 550, 551)
#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/semaphore.h>
#include <linux/delay.h>
#include <linux/errno.h>

#define N 5	/* philosophers and forks */

static struct semaphore fork_sem[N];	/* one per fork, 1 = free */
static struct semaphore waiter;		/* lets only N-1 philosophers in */
static int use_waiter;			/* 0 = naive, 1 = waiter */

/* reset the forks and the waiter */
SYSCALL_DEFINE1(dp_init, int, mode)
{
	int i;

	for (i = 0; i < N; i++)
		sema_init(&fork_sem[i], 1);
	sema_init(&waiter, N - 1);
	use_waiter = (mode != 0);
	printk(KERN_INFO "dining: init done, waiter %s\n",
	       use_waiter ? "ON" : "OFF");
	return 0;
}

/* take the left fork, then the right fork */
SYSCALL_DEFINE1(dp_pickup, int, id)
{
	int left, right;

	if (id < 0 || id >= N)
		return -EINVAL;
	left = id;
	right = (id + 1) % N;

	if (use_waiter && down_interruptible(&waiter))
		return -EINTR;
	if (down_interruptible(&fork_sem[left]))
		goto undo_waiter;
	msleep(100);	/* makes the naive version deadlock */
	if (down_interruptible(&fork_sem[right]))
		goto undo_left;
	return 0;

undo_left:
	up(&fork_sem[left]);
undo_waiter:
	if (use_waiter)
		up(&waiter);
	return -EINTR;
}

/* give back both forks and the seat */
SYSCALL_DEFINE1(dp_putdown, int, id)
{
	if (id < 0 || id >= N)
		return -EINVAL;
	up(&fork_sem[id]);
	up(&fork_sem[(id + 1) % N]);
	if (use_waiter)
		up(&waiter);
	return 0;
}
