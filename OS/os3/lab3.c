#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>

#define SESSION_START 1799625600LL /* 2027-01-11 00:00:00 UTC */

static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(struct file *file, char __user *buffer,
                             size_t buffer_length, loff_t *offset)
{
	char message[64];
	long long left = SESSION_START - ktime_get_real_seconds();
	int length;

	if (left < 0)
		left = 0;
	length = scnprintf(message, sizeof(message),
			   "Seconds until session: %lld\n", left);
	return simple_read_from_buffer(buffer, buffer_length, offset,
				       message, length);
}

static const struct proc_ops proc_file_ops = {
	.proc_read = procfile_read,
};

static int __init tsulab_init(void)
{
	proc_file = proc_create("tsulab", 0444, NULL, &proc_file_ops);
	if (!proc_file)
		return -ENOMEM;
	pr_info("Welcome to the Tomsk State University\n");
	return 0;
}

static void __exit tsulab_exit(void)
{
	proc_remove(proc_file);
	pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("TSU lab: /proc/tsulab");
