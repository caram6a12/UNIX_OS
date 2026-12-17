#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/version.h>
#include <linux/numa.h>
#include <linux/blkdev.h>
#include <linux/bio.h>

#define DEV_NAME "zerodev"

static int size_mb = 1024;
module_param(size_mb, int, 0444);
MODULE_PARM_DESC(size_mb, "Device size in MiB");

static int major;
static struct gendisk *disk;

static void zerodev_submit_bio(struct bio *bio)
{
	if (bio_op(bio) != REQ_OP_READ) {
		bio_io_error(bio);
		return;
	}
	zero_fill_bio(bio);
	bio_endio(bio);
}

static const struct block_device_operations zerodev_fops = {
	.owner = THIS_MODULE,
	.submit_bio = zerodev_submit_bio,
};

static int __init zerodev_init(void)
{
	int ret;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
	struct queue_limits lim = { };
#endif

	if (size_mb <= 0)
		return -EINVAL;

	major = register_blkdev(0, DEV_NAME);
	if (major < 0)
		return major;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 9, 0)
	disk = blk_alloc_disk(&lim, NUMA_NO_NODE);
	if (IS_ERR(disk)) {
		ret = PTR_ERR(disk);
		goto err_unregister;
	}
#else
	disk = blk_alloc_disk(NUMA_NO_NODE);
	if (!disk) {
		ret = -ENOMEM;
		goto err_unregister;
	}
#endif

	disk->major = major;
	disk->first_minor = 0;
	disk->minors = 1;
	disk->flags |= GENHD_FL_NO_PART;
	disk->fops = &zerodev_fops;
	snprintf(disk->disk_name, DISK_NAME_LEN, "%s", DEV_NAME);
	set_capacity(disk, (sector_t)size_mb * 2048);
	set_disk_ro(disk, true);

	ret = add_disk(disk);
	if (ret) {
		put_disk(disk);
		goto err_unregister;
	}

	pr_info("/dev/%s created, %d MiB\n", DEV_NAME, size_mb);
	return 0;

err_unregister:
	unregister_blkdev(major, DEV_NAME);
	return ret;
}

static void __exit zerodev_exit(void)
{
	del_gendisk(disk);
	put_disk(disk);
	unregister_blkdev(major, DEV_NAME);
	pr_info("/dev/%s removed\n", DEV_NAME);
}

module_init(zerodev_init);
module_exit(zerodev_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only block device that returns zeros");
