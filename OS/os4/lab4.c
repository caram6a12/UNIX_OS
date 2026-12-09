#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/random.h>

#define WORKS 5

struct lab_work {
	struct work_struct work;
	unsigned int id;
	unsigned int stages;
	unsigned int completed;
};

static struct workqueue_struct *queue;
static struct lab_work *items[WORKS];
static bool stopping;

static void lab_work_handler(struct work_struct *work)
{
	struct lab_work *item = container_of(work, struct lab_work, work);
	unsigned int stage;

	for (stage = 0; stage < item->stages; ++stage) {
		if (READ_ONCE(stopping))
			return;
		pr_info("work %u: stage %u/%u\n",
			item->id, stage + 1, item->stages);
		msleep(1000);
		item->completed = stage + 1;
	}
	pr_info("work %u: all stages done\n", item->id);
}

static int __init tsulab_init(void)
{
	int i;

	pr_info("Welcome to the Tomsk State University\n");

	queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, 2);
	if (!queue)
		return -ENOMEM;

	for (i = 0; i < WORKS; ++i) {
		items[i] = kzalloc(sizeof(*items[i]), GFP_KERNEL);
		if (!items[i])
			break;
		items[i]->id = i + 1;
		items[i]->stages = 3 + get_random_u32() % 4;
		INIT_WORK(&items[i]->work, lab_work_handler);
		queue_work(queue, &items[i]->work);
	}
	return 0;
}

static void __exit tsulab_exit(void)
{
	int i;

	WRITE_ONCE(stopping, true);
	for (i = 0; i < WORKS && items[i]; ++i) {
		cancel_work_sync(&items[i]->work);
		if (items[i]->completed == items[i]->stages)
			pr_info("work %u: finished (%u/%u stages)\n", items[i]->id,
				items[i]->completed, items[i]->stages);
		else
			pr_info("work %u: cancelled (%u/%u stages)\n", items[i]->id,
				items[i]->completed, items[i]->stages);
		kfree(items[i]);
	}
	destroy_workqueue(queue);
	pr_info("all works finished or cancelled, queue destroyed\n");
	pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("TSU lab: workqueue");
