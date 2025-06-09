#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "blocklist.h"
#include "command_handler.h"
#include "syscall_buffer.h"

#define MAX_CMD_LEN 256

bool logging_enabled = true;
int syscall_level = 1;

// Each reader gets its own monitor data
struct monitor_private_data {
	unsigned int read_count;
};

ssize_t
control_read(struct file* file, char __user* buf, size_t count, loff_t* ppos)
{
	char msg[64];
	int len;

	if (*ppos > 0) return 0;

	len = snprintf(msg, sizeof(msg), "logging=%d level=%d\n", logging_enabled,
				   syscall_level);
	if (copy_to_user(buf, msg, len)) return -EFAULT;

	*ppos += len;

	return len;
}

ssize_t control_write(struct file* file,
					  const char __user* buffer,
					  size_t count,
					  loff_t* ppos)
{
	char command_buffer[MAX_CMD_LEN];

	if (count >= sizeof(command_buffer)) return -EINVAL;

	if (copy_from_user(command_buffer, buffer, count)) return -EFAULT;

	command_buffer[count] = '\0';
	if (count > 0 && command_buffer[count - 1] == '\n')
		command_buffer[count - 1] = '\0';

	pr_info("syscall_monitor: received command: %s\n", command_buffer);

	if (strcmp(command_buffer, "startlogging") == 0) {
		logging_enabled = true;
		pr_info("syscall_monitor: logging enabled\n");
	} else if (strcmp(command_buffer, "stoplogging") == 0) {
		logging_enabled = false;
		pr_info("syscall_monitor: logging disabled\n");
	} else {
		int level;

		if (sscanf(command_buffer, "setsyscalllevel %d", &level) == 1) {
			if (level >= 1 && level <= 3) {
				syscall_level = level;
				pr_info("syscall_monitor: syscall level set to %d\n", level);
			} else {
				pr_warn("syscall_monitor: invalid syscall level: %d\n", level);
			}
		} else {
			char cmd[16];
			char path[256];

			if (sscanf(command_buffer, "%15s %255s", cmd, path) == 2) {
				if (strcmp(cmd, "block") == 0) {
					int ret = blocklist_add(path);

					if (ret == 0)
						pr_info("syscall_monitor: blocked %s\n", path);
					else
						pr_warn(
							"syscall_monitor: failed to block %s (err=%d)\n",
							path, ret);
				} else if (strcmp(cmd, "unblock") == 0) {
					int ret = blocklist_remove(path);

					if (ret == 0)
						pr_info("syscall_monitor: unblocked %s\n", path);
					else
						pr_warn(
							"syscall_monitor: failed to unblock %s (err=%d)\n",
							path, ret);
				} else {
					pr_warn("syscall_monitor: unknown command: %s\n", cmd);
				}
			} else {
				pr_warn("syscall_monitor: unknown command\n");
			}
		}
	}

	return count;
}

static int monitor_open(struct inode* inode, struct file* file)
{
	struct monitor_private_data* priv;

	priv = kmalloc(sizeof(*priv), GFP_KERNEL);
	if (!priv) return -ENOMEM;

	priv->read_count = 0;
	file->private_data = priv;

	return 0;
}

static int monitor_release(struct inode* inode, struct file* file)
{
	kfree(file->private_data);

	return 0;
}

ssize_t
monitor_read(struct file* file, char __user* buffer, size_t count, loff_t* ppos)
{
	struct monitor_private_data* priv = file->private_data;
	struct syscall_record rec;
	int ret;
	size_t len;
	ssize_t bytes_copied = 0;

	while (count > 0) {
		ret = syscall_buffer_read(&rec);
		if (ret == -EAGAIN)
			break;
		else if (ret < 0)
			return ret;

		len = strnlen(rec.data, MAX_SYSCALL_RECORD_LEN);

		// Check if we can fit this record in buffer
		if (len + 1 > count) break;

		if (copy_to_user(buffer, rec.data, len)) return -EFAULT;

		buffer += len;
		bytes_copied += len;
		count -= len;
		priv->read_count++;
	}

	return bytes_copied;
}

#ifdef USE_OLD_PROC_OPS
/* Old kernels use file_operations */
const struct file_operations syscall_monitor_control_fops = {
    .read = control_read,
    .write = control_write,
};

const struct file_operations syscall_monitor_monitor_fops = {
    .open = monitor_open,
    .release = monitor_release,
    .read = monitor_read,
};
#else
/* New kernels use proc_ops */
struct proc_ops syscall_monitor_control_ops = {
    .proc_read = control_read,
    .proc_write = control_write,
};

struct proc_ops syscall_monitor_monitor_ops = {
    .proc_open = monitor_open,
    .proc_release = monitor_release,
    .proc_read = monitor_read,
};
#endif
