#include <linux/module.h>
#include <linux/proc_fs.h>

#include "command_handler.h"

#define PROC_FILENAME "syscallmon"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Syscall Monitor Team");
MODULE_DESCRIPTION("Kernel module to monitor and control syscall access");
MODULE_VERSION("0.2");

static struct proc_dir_entry* proc_entry;

/**
 * Initializes the syscall monitor module.
 *
 * This function creates a procfs entry (`/proc/syscallmon`) and sets up the
 * necessary handlers for reading and writing to the procfs node.
 *
 * @return 0 on success, or a negative error code on failure.
 */
static int __init syscallmon_init(void)
{
    proc_entry = proc_create(PROC_FILENAME, 0666, NULL, &syscallmon_proc_ops);
    if (!proc_entry) {
        pr_err("syscallmon: failed to create /proc/%s\n", PROC_FILENAME);
        return -ENOMEM;
    }

    pr_info("syscallmon: module loaded, /proc/%s created\n", PROC_FILENAME);
    return 0;
}

/**
 * Cleans up the syscall monitor module.
 *
 * This function removes the procfs entry (`/proc/syscallmon`) and performs
 * any necessary cleanup before the module is unloaded.
 * NOTE: In final project iteration this function should not be implemented to prohibit driver unloading.
 */
static void __exit syscallmon_exit(void)
{
    if (proc_entry)
        proc_remove(proc_entry);

    pr_info("syscallmon: module unloaded\n");
}

module_init(syscallmon_init);
module_exit(syscallmon_exit);
