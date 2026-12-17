#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/mm.h>
#include <linux/sched/mm.h>
#include <linux/sched/signal.h>
#include <linux/pid.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>

#define PROC_NAME "memstat_g10"
#define THRESHOLD_MB 64UL
#define THRESHOLD_BYTES (THRESHOLD_MB * 1024UL * 1024UL)

static pid_t target_pid = -1;
static DEFINE_MUTEX(memstat_lock);

static struct task_struct *find_task_by_pid_safe(pid_t nr)
{
	struct pid *pid_struct;
	struct task_struct *task;

	if (nr <= 0)
		return NULL;

	rcu_read_lock();
	pid_struct = find_vpid(nr);
	task = pid_struct ? pid_task(pid_struct, PIDTYPE_PID) : NULL;
	if (task)
		get_task_struct(task);
	rcu_read_unlock();

	return task;
}

static int memstat_show(struct seq_file *m, void *v)
{
	struct sysinfo si;
	struct task_struct *task;

	si_meminfo(&si);

	seq_printf(m, "Group: 10 | Threshold: %lu MB\n", THRESHOLD_MB);
	seq_printf(m, "Total RAM (KB): %lu\n", si.totalram * (si.mem_unit / 1024UL));
	seq_printf(m, "Free RAM  (KB): %lu\n", si.freeram * (si.mem_unit / 1024UL));

	mutex_lock(&memstat_lock);
	if (target_pid <= 0) {
		seq_printf(m, "Target PID: none (write a PID to /proc/%s to inspect)\n", PROC_NAME);
		mutex_unlock(&memstat_lock);
		return 0;
	}

	task = find_task_by_pid_safe(target_pid);
	if (!task) {
		seq_printf(m, "Target PID: %d (not found or exited)\n", target_pid);
		mutex_unlock(&memstat_lock);
		return 0;
	}

	seq_printf(m, "Target PID: %d (%s)\n", task_pid_nr(task), task->comm);
	seq_printf(m, "Minor Page Faults (min_flt): %lu\n", task->min_flt);
	seq_printf(m, "Major Page Faults (maj_flt): %lu\n", task->maj_flt);

	{
		struct mm_struct *mm = get_task_mm(task);

		if (mm) {
			unsigned long vm_bytes = mm->total_vm << PAGE_SHIFT;
			unsigned long rss_pages = get_mm_rss(mm);
			unsigned long rss_bytes = rss_pages << PAGE_SHIFT;

			seq_printf(m, "Virtual Memory Size (KB): %lu\n", vm_bytes / 1024UL);
			seq_printf(m, "Resident Pages: %lu (%lu KB)\n",
				   rss_pages, rss_bytes / 1024UL);
			seq_printf(m, "Memory Areas (map_count): %d\n", mm->map_count);

			if (rss_bytes > THRESHOLD_BYTES) {
				pr_warn("memstat_g10: PID %d (%s) RSS %lu MB exceeds %lu MB threshold\n",
					task_pid_nr(task), task->comm,
					rss_bytes / (1024UL * 1024UL), THRESHOLD_MB);
			}

			mmput(mm);
		} else {
			seq_puts(m, "Memory map: none (kernel thread)\n");
		}
	}

	put_task_struct(task);
	mutex_unlock(&memstat_lock);
	return 0;
}

static int memstat_open(struct inode *inode, struct file *file)
{
	return single_open(file, memstat_show, NULL);
}

static ssize_t memstat_write(struct file *file, const char __user *ubuf,
			     size_t count, loff_t *ppos)
{
	char buf[32];
	long val;
	int ret;

	if (count == 0 || count >= sizeof(buf))
		return -EINVAL;

	if (copy_from_user(buf, ubuf, count))
		return -EFAULT;

	buf[count] = '\0';
	ret = kstrtol(strstrip(buf), 10, &val);
	if (ret != 0 || val <= 0)
		return -EINVAL;

	mutex_lock(&memstat_lock);
	target_pid = (pid_t)val;
	mutex_unlock(&memstat_lock);

	return count;
}

static const struct proc_ops memstat_proc_ops = {
	.proc_open    = memstat_open,
	.proc_read    = seq_read,
	.proc_write   = memstat_write,
	.proc_lseek   = seq_lseek,
	.proc_release = single_release,
};

static struct proc_dir_entry *memstat_entry;

static int __init memstat_init(void)
{
	memstat_entry = proc_create(PROC_NAME, 0666, NULL, &memstat_proc_ops);
	if (!memstat_entry) {
		pr_err("memstat_g10: failed to create /proc/%s\n", PROC_NAME);
		return -ENOMEM;
	}
	pr_info("memstat_g10: loaded (/proc/%s, threshold=%lu MB)\n",
		PROC_NAME, THRESHOLD_MB);
	return 0;
}

static void __exit memstat_exit(void)
{
	proc_remove(memstat_entry);
	pr_info("memstat_g10: unloaded\n");
}

module_init(memstat_init);
module_exit(memstat_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Group 10 - SciCoreOS");
MODULE_DESCRIPTION("Memory statistics module for Group 10");
