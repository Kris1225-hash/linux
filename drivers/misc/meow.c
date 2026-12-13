// SPDX-License-Identifier: GPL-2.0-only
/* /dev/meow - a read-only stream of cat sounds */

#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/random.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

static const char * const meows[] = {
	"meow ", "mrow ", "mrrp ", "mrrrow ", "nya ",
	"nyan ", "mew ", "miau ", "miaow ", "meooooow ",
	"mrp ", "mlem ", "mreow ", "mewmew ", "nyaaaa ",
	"mrrr ", "mraow ", "maow ", "meep ", "mreep ",
	"meowww ", "mrawr ", "nyaow ", "nyow ", "mrrnya ",
	"meow~ ", "meow:3 ", "mrrrrp ", "mrrow ", "mew~ ",
	"mya ", "myaw ", "myaow ", "mrrm ", "mrrmeow ",
	"mrrmew ", "mroww ", "mraaa ", "mewp ", "meww ",
	"nyam ", "nyap ", "nyaa~ ", "mrow~ ", "mrrrp~ ",
	"mrawww ", "mroooow ", "meowmeow ", "mrrnyaaa ", "mrrp:3 ",
	"mrrr... ", "mweh ", "mrrh ", "meep... ", "mff ",
	"MRAOW ", "MEOW!! ", "MEEEEOW ", "MRRRAAAAH ", "NYAAAA ",
	"mrrp? ", "mew? ", "nya?? ", "mrow? ", "prrt? ",
	"prrrrr ", "mrrp~ ", "nyaaa:3 ", "brrrp ", "purrr~ ",
	"hssss ", "ekekekek ", "kekeke ", "grrrr ", "meo- ",
};

static const char *meow_next(void)
{
	u32 roll = get_random_u32_below(1000000U * ARRAY_SIZE(meows));

	/* Each block of ARRAY_SIZE(meows) rolls is one chance in a million. */
	if (roll < ARRAY_SIZE(meows))
		return "hello ";
	if (roll < 101 * ARRAY_SIZE(meows))
		return "m̷e̷o̷w̷ ";
	return meows[roll % ARRAY_SIZE(meows)];
}

struct meow_state {
	struct mutex lock;
	const char *next;
	size_t remaining;
};

static int meow_open(struct inode *inode, struct file *file)
{
	struct meow_state *state;

	state = kzalloc_obj(*state);
	if (!state)
		return -ENOMEM;

	mutex_init(&state->lock);
	file->private_data = state;
	return stream_open(inode, file);
}

static int meow_release(struct inode *inode, struct file *file)
{
	kfree(file->private_data);
	return 0;
}

static ssize_t meow_read(struct file *file, char __user *buf, size_t count,
			 loff_t *ppos)
{
	struct meow_state *state = file->private_data;
	size_t done = 0;

	count = min_t(size_t, count, PAGE_SIZE);
	if (mutex_lock_interruptible(&state->lock))
		return -ERESTARTSYS;

	while (done < count) {
		size_t n, copied;

		if (!state->remaining) {
			state->next = meow_next();
			state->remaining = strlen(state->next);
		}

		n = min(count - done, state->remaining);
		copied = n - copy_to_user(buf + done, state->next, n);
		state->next += copied;
		state->remaining -= copied;
		done += copied;
		if (copied != n)
			break;
	}
	mutex_unlock(&state->lock);

	if (!done && count)
		return -EFAULT;
	return done;
}

static const struct file_operations meow_fops = {
	.owner		= THIS_MODULE,
	.open		= meow_open,
	.release	= meow_release,
	.read		= meow_read,
};

static struct miscdevice meow_dev = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "meow",
	.fops	= &meow_fops,
	.mode	= 0444,
};
module_misc_device(meow_dev);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Feline character device");
