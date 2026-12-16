#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>

#define PROC_NAME "schedinfo_g10"

static int policy_filter = -1;
module_param(policy_filter, int, 0644);
MODULE_PARM_DESC(policy_filter, "Filter by scheduling policy (-1 = all, 0 = NORMAL, 1 = FIFO, 2 = RR, 3 = BATCH, 5 = IDLE)");

static int min_nice = -20;
module_param(min_nice, int, 0644);
MODULE_PARM_DESC(min_nice, "Minimum nice value inclusive (-20 to 19)");

static int max_nice = 19;
module_param(max_nice, int, 0644);
MODULE_PARM_DESC(max_nice, "Maximum nice value inclusive (-20 to 19)");

static const char *policy_name(unsigned int policy)
{
	switch (policy) {
	case SCHED_NORMAL:
		return "SCHED_NORMAL";
	case SCHED_FIFO:
		return "SCHED_FIFO";
	case SCHED_RR:
		return "SCHED_RR";
	case SCHED_BATCH:
		return "SCHED_BATCH";
	case SCHED_IDLE:
		return "SCHED_IDLE";
#ifdef SCHED_DEADLINE
	case SCHED_DEADLINE:
		return "SCHED_DEADLINE";
#endif
	default:
		return "OTHER";
	}
}

static int schedinfo_show(struct seq_file *m, void *v)
{
	struct task_struct *p;
	struct task_struct *t;

	if (min_nice > max_nice) {
		seq_printf(m, "Invalid nice range: min_nice (%d) > max_nice (%d)\n",
			   min_nice, max_nice);
		return 0;
	}

	seq_printf(m, "# Group 10 | policy_filter=%d | nice=[%d..%d]\n",
		   policy_filter, min_nice, max_nice);
	seq_printf(m, "%-8s %-20s %-6s %-15s %-12s %-12s\n",
		   "PID", "COMM", "NICE", "POLICY", "NVCSW", "NIVCSW");

	rcu_read_lock();
	for_each_process(p) {
		for_each_thread(p, t) {
			int nice_val = task_nice(t);

			if (policy_filter >= 0 && (int)t->policy != policy_filter)
				continue;
			if (nice_val < min_nice || nice_val > max_nice)
				continue;

			seq_printf(m, "%-8d %-20s %-6d %-15s %-12llu %-12llu\n",
				   task_pid_nr(t),
				   t->comm,
				   nice_val,
				   policy_name(t->policy),
				   (unsigned long long)t->nvcsw,
				   (unsigned long long)t->nivcsw);
		}
	}
	rcu_read_unlock();

	return 0;
}

static int schedinfo_open(struct inode *inode, struct file *file)
{
	return single_open(file, schedinfo_show, NULL);
}

static const struct proc_ops schedinfo_proc_ops = {
	.proc_open    = schedinfo_open,
	.proc_read    = seq_read,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};

static struct proc_dir_entry *schedinfo_entry;

static int __init schedinfo_init(void)
{
	schedinfo_entry = proc_create(PROC_NAME, 0444, NULL, &schedinfo_proc_ops);
	if (!schedinfo_entry) {
		pr_err("schedinfo_g10: failed to create /proc/%s\n", PROC_NAME);
		return -ENOMEM;
	}
	pr_info("schedinfo_g10: loaded (/proc/%s)\n", PROC_NAME);
	return 0;
}

static void __exit schedinfo_exit(void)
{
	proc_remove(schedinfo_entry);
	pr_info("schedinfo_g10: unloaded\n");
}

module_init(schedinfo_init);
module_exit(schedinfo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Group 10 - SciCoreOS");
MODULE_DESCRIPTION("Process scheduler info module for Group 10");
