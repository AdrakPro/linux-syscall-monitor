#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>

#include "blocklist.h"
#include "syscall_buffer.h"

#define MAX_CMD_LEN 256

static bool logging_enabled = false;
static int syscall_level = 1;

/**
 * control_read - Outputs current logging status and syscall level.
 * @file: Pointer to the file structure.
 * @buf: User-space buffer to copy the data to.
 * @count: Number of bytes requested by user.
 * @ppos: Pointer to file offset; used to ensure read-once semantics.
 *
 * Formats and returns a string like "logging=1 level=2\n".
 * Only allows a single read per open by checking *ppos.
 *
 * Return: Number of bytes read, 0 if already read, or -EFAULT on error.
 */
ssize_t control_read(struct file* file, char __user* buf, size_t count, loff_t* ppos);

/**
 * control_write - Parses and executes control commands.
 * @file: Pointer to the file structure.
 * @buffer: User-space string containing the command.
 * @count: Number of bytes in the input.
 * @ppos: Pointer to file offset (unused).
 *
 * Handles commands:
 *   - "startlogging" / "stoplogging"
 *   - "setsyscalllevel <1–3>"
 *   - "block <path>" / "unblock <path>"
 *
 * Commands exceeding MAX_CMD_LEN are rejected. Trailing newlines are stripped.
 * Errors and unknown commands are logged with pr_warn.
 *
 * Return: Number of bytes written, -EINVAL for overly long input,
 * or -EFAULT if copying from user-space fails.
 */
ssize_t control_write(struct file* file, const char __user* buffer, size_t count, loff_t* ppos);

/**
 * monitor_read - Reads a single syscall record from the ring buffer.
 * @file: Pointer to the file structure.
 * @buffer: User-space buffer to copy the record to.
 * @count: Maximum number of bytes to copy.
 * @ppos: Pointer to file offset; prevents repeated reads.
 *
 * Reads one syscall_record (if available) and copies its string
 * to user space. Each read call retrieves one entry. If *ppos > 0,
 * or no data is available, returns 0.
 *
 * Return: Number of bytes copied, 0 if no data or already read,
 * or -EFAULT on user-space copy failure.
 */
ssize_t monitor_read(struct file* file, char __user* buffer, size_t count, loff_t* ppos);

ssize_t control_read(struct file* file, char __user* buf, size_t count, loff_t* ppos) {
    char msg[64];
    int len;

    if (*ppos > 0)
        return 0;

    len = snprintf(msg, sizeof(msg), "logging=%d level=%d\n", logging_enabled, syscall_level);
    if (copy_to_user(buf, msg, len))
        return -EFAULT;

    *ppos += len;
    return len;
}

ssize_t control_write(struct file* file, const char __user* buffer, size_t count, loff_t* ppos) {
    char command_buffer[MAX_CMD_LEN];

    if (count >= sizeof(command_buffer))
        return -EINVAL;

    if (copy_from_user(command_buffer, buffer, count))
        return -EFAULT;

    command_buffer[count] = '\0';
    if (count > 0 && command_buffer[count - 1] == '\n')
        command_buffer[count - 1] = '\0';

    pr_info("syscall_monitor: received command: %s\n", command_buffer);

    if (strcmp(command_buffer, "startlogging") == 0) {
        logging_enabled = true;
        pr_info("syscall_monitor: logging enabled\n");
    }
    else if (strcmp(command_buffer, "stoplogging") == 0) {
        logging_enabled = false;
        pr_info("syscall_monitor: logging disabled\n");
    }
    else {
        int level;
        if (sscanf(command_buffer, "setsyscalllevel %d", &level) == 1) {
            if (level >= 1 && level <= 3) {
                syscall_level = level;
                pr_info("syscall_monitor: syscall level set to %d\n", level);
            }
            else {
                pr_warn("syscall_monitor: invalid syscall level: %d\n", level);
            }
        }
        else {
            char cmd[16];
            char path[256];

            if (sscanf(command_buffer, "%15s %255s", cmd, path) == 2) {
                if (strcmp(cmd, "block") == 0) {
                    int ret = blocklist_add(path);
                    if (ret == 0)
                        pr_info("syscall_monitor: blocked %s\n", path);
                    else
                        pr_warn("syscall_monitor: failed to block %s (err=%d)\n", path, ret);
                }
                else if (strcmp(cmd, "unblock") == 0) {
                    int ret = blocklist_remove(path);
                    if (ret == 0)
                        pr_info("syscall_monitor: unblocked %s\n", path);
                    else
                        pr_warn("syscall_monitor: failed to unblock %s (err=%d)\n", path, ret);
                }
                else {
                    pr_warn("syscall_monitor: unknown command: %s\n", cmd);
                }
            }
            else {
                pr_warn("syscall_monitor: unknown command\n");
            }
        }
    }
    return count;
}

struct proc_ops syscall_monitor_control_ops = {
    .proc_read = control_read,
    .proc_write = control_write,
};

ssize_t monitor_read(struct file* file, char __user* buffer, size_t count, loff_t* ppos)
{
    struct syscall_record rec;
    int ret;
    size_t len;

    if (*ppos > 0)
        return 0;

    ret = syscall_buffer_read(&rec);
    if (ret <= 0)
        return 0;

    len = strnlen(rec.data, MAX_SYSCALL_RECORD_LEN);
    if (len > count)
        len = count;

    if (copy_to_user(buffer, rec.data, len))
        return -EFAULT;

    *ppos += len;
    return len;
}

struct proc_ops syscall_monitor_monitor_ops = {
    .proc_read = monitor_read,
};
