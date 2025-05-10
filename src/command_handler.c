#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>

#include "blocklist.h"
#include "syscall_buffer.h"

#define MAX_CMD_LEN 256

static bool logging_enabled = false;
static int syscall_level = 1;

/**
 * Handles writing commands to the `/proc/syscallmon` procfs entry.
 *
 * This function processes commands written to the procfs node, such as:
 * - `startlogging`: Enables syscall logging.
 * - `stoplogging`: Disables syscall logging.
 * - `setsyscalllevel <level>`: Sets the syscall logging level (1-3).
 * - `block <path>`: Adds a path to the blocklist.
 * - `unblock <path>`: Removes a path from the blocklist.
 *
 * @param file Pointer to the file structure.
 * @param buffer User-space buffer containing the command.
 * @param count Number of bytes in the buffer.
 * @param ppos Pointer to the file position (unused).
 * @return Number of bytes written on success, or a negative error code on failure.
 */
ssize_t syscallmon_read(struct file* file, char __user* buffer, size_t count, loff_t* ppos);

/**
 * Handles reading syscall records from the `/proc/syscallmon` procfs entry.
 *
 * This function retrieves syscall records from the buffer and copies them to
 * the user-space buffer provided. It blocks if no new data is available.
 *
 * @param file Pointer to the file structure.
 * @param buffer User-space buffer where the syscall record will be copied.
 * @param count Maximum number of bytes to copy to the buffer.
 * @param ppos Pointer to the file position (used to track read progress).
 * @return Number of bytes read on success, or a negative error code on failure.
 */
ssize_t syscallmon_write(struct file* file, const char __user* buffer, size_t count, loff_t* ppos);

ssize_t syscallmon_write(struct file* file, const char __user* buffer, size_t count, loff_t* ppos) {
    char command_buffer[MAX_CMD_LEN];

    if (count >= sizeof(command_buffer))
        return -EINVAL;

    if (copy_from_user(command_buffer, buffer, count))
        return -EFAULT;

    command_buffer[count] = '\0';
    if (count > 0 && command_buffer[count - 1] == '\n')
        command_buffer[count - 1] = '\0';

    pr_info("syscallmon: received command: %s\n", command_buffer);

    if (strcmp(command_buffer, "startlogging") == 0) {
        logging_enabled = true;
        pr_info("syscallmon: logging enabled\n");
    }
    else if (strcmp(command_buffer, "stoplogging") == 0) {
        logging_enabled = false;
        pr_info("syscallmon: logging disabled\n");
    }
    else {
        int level;
        if (sscanf(command_buffer, "setsyscalllevel %d", &level) == 1) {
            if (level >= 1 && level <= 3) {
                syscall_level = level;
                pr_info("syscallmon: syscall level set to %d\n", level);
            }
            else {
                pr_warn("syscallmon: invalid syscall level: %d\n", level);
            }
        }
        else {
            char cmd[16];
            char path[256];

            if (sscanf(command_buffer, "%15s %255s", cmd, path) == 2) {
                if (strcmp(cmd, "block") == 0) {
                    int ret = blocklist_add(path);
                    if (ret == 0)
                        pr_info("syscallmon: blocked %s\n", path);
                    else
                        pr_warn("syscallmon: failed to block %s (err=%d)\n", path, ret);
                }
                else if (strcmp(cmd, "unblock") == 0) {
                    int ret = blocklist_remove(path);
                    if (ret == 0)
                        pr_info("syscallmon: unblocked %s\n", path);
                    else
                        pr_warn("syscallmon: failed to unblock %s (err=%d)\n", path, ret);
                }
                else {
                    pr_warn("syscallmon: unknown command: %s\n", cmd);
                }
            }
            else {
                pr_warn("syscallmon: unknown command\n");
            }
        }
    }
    return count;
}

ssize_t syscallmon_read(struct file* file, char __user* buffer, size_t count, loff_t* ppos)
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

struct proc_ops syscallmon_proc_ops = {
    .proc_read = syscallmon_read,
    .proc_write = syscallmon_write,
};
