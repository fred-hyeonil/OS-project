#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/types.h>
#include <linux/syscalls.h>

SYSCALL_DEFINE1(procsched, pid_t, pid) {
    struct task_struct *task;

    rcu_read_lock();
    task = find_task_by_vpid(pid);
    if (!task) {
        rcu_read_unlock();
        return -ESRCH;
    }

    int pcount = task->sched_info.pcount;
    rcu_read_unlock();
    return pcount;
}
