#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/ioctl.h>
#include <linux/string.h>

#define DEV_NAME   "group10"
#define CLASS_NAME "group10_class"
#define BUF_SIZE   3072  /* ((10 mod 4) + 1) KB = 3 KB */

#define GROUP_IOC_MAGIC  'G'
#define GROUP_IOC_CLEAR  _IO(GROUP_IOC_MAGIC, 1)
#define GROUP_IOC_COUNT  _IOR(GROUP_IOC_MAGIC, 2, int)

static dev_t dev_num;
static struct cdev group_cdev;
static struct class *group_class;
static char dev_buf[BUF_SIZE];
static size_t data_len;
static DEFINE_MUTEX(buf_mutex);

static int group_open(struct inode *inode, struct file *file)
{
	pr_info("group10: device opened\n");
	return 0;
}

static int group_release(struct inode *inode, struct file *file)
{
	pr_info("group10: device closed\n");
	return 0;
}

static ssize_t group_read(struct file *file, char __user *ubuf,
			  size_t count, loff_t *ppos)
{
	ssize_t ret;

	if (mutex_lock_interruptible(&buf_mutex))
		return -ERESTARTSYS;

	if (*ppos >= data_len) {
		mutex_unlock(&buf_mutex);
		return 0;
	}

	if (count > data_len - *ppos)
		count = data_len - *ppos;

	if (copy_to_user(ubuf, dev_buf + *ppos, count)) {
		mutex_unlock(&buf_mutex);
		return -EFAULT;
	}

	*ppos += count;
	ret = count;
	mutex_unlock(&buf_mutex);
	return ret;
}

static ssize_t group_write(struct file *file, const char __user *ubuf,
			   size_t count, loff_t *ppos)
{
	size_t space;

	if (mutex_lock_interruptible(&buf_mutex))
		return -ERESTARTSYS;

	if (data_len >= BUF_SIZE) {
		mutex_unlock(&buf_mutex);
		return -ENOSPC;
	}

	space = BUF_SIZE - data_len;
	if (count > space)
		count = space;

	if (copy_from_user(dev_buf + data_len, ubuf, count)) {
		mutex_unlock(&buf_mutex);
		return -EFAULT;
	}

	data_len += count;
	*ppos = data_len;
	mutex_unlock(&buf_mutex);
	return count;
}

static long group_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int count;

	switch (cmd) {
	case GROUP_IOC_CLEAR:
		if (mutex_lock_interruptible(&buf_mutex))
			return -ERESTARTSYS;
		memset(dev_buf, 0, BUF_SIZE);
		data_len = 0;
		mutex_unlock(&buf_mutex);
		pr_info("group10: buffer cleared via ioctl\n");
		return 0;

	case GROUP_IOC_COUNT:
		if (mutex_lock_interruptible(&buf_mutex))
			return -ERESTARTSYS;
		count = (int)data_len;
		mutex_unlock(&buf_mutex);
		if (copy_to_user((int __user *)arg, &count, sizeof(count)))
			return -EFAULT;
		return 0;

	default:
		return -ENOTTY;
	}
}

static const struct file_operations group_fops = {
	.owner          = THIS_MODULE,
	.open           = group_open,
	.release        = group_release,
	.read           = group_read,
	.write          = group_write,
	.unlocked_ioctl = group_ioctl,
};

static int __init group_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&dev_num, 0, 1, DEV_NAME);
	if (ret < 0)
		return ret;

	cdev_init(&group_cdev, &group_fops);
	ret = cdev_add(&group_cdev, dev_num, 1);
	if (ret < 0) {
		unregister_chrdev_region(dev_num, 1);
		return ret;
	}

	group_class = class_create(CLASS_NAME);
	if (IS_ERR(group_class)) {
		cdev_del(&group_cdev);
		unregister_chrdev_region(dev_num, 1);
		return PTR_ERR(group_class);
	}

	if (IS_ERR(device_create(group_class, NULL, dev_num, NULL, DEV_NAME))) {
		class_destroy(group_class);
		cdev_del(&group_cdev);
		unregister_chrdev_region(dev_num, 1);
		return -EINVAL;
	}

	pr_info("group10: loaded (/dev/%s, buffer=%d bytes)\n", DEV_NAME, BUF_SIZE);
	return 0;
}

static void __exit group_exit(void)
{
	device_destroy(group_class, dev_num);
	class_destroy(group_class);
	cdev_del(&group_cdev);
	unregister_chrdev_region(dev_num, 1);
	pr_info("group10: unloaded\n");
}

module_init(group_init);
module_exit(group_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Group 10 - SciCoreOS");
MODULE_DESCRIPTION("Character device driver for Group 10 (/dev/group10, 3 KB buffer)");
