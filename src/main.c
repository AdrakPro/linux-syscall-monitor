#include "command_handler.h"
#include "syscall_buffer.h"
#include "syscall_hooks.h"
#include <linux/module.h>
#include <linux/proc_fs.h>

#define PROC_DIRNAME "syscall_monitor"
#define CONTROL_FILENAME "control"
#define MONITOR_FILENAME "monitor"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Apriorit linux syscall monitoring");
MODULE_DESCRIPTION("Kernel module to monitor and control syscall access");
MODULE_VERSION("0.5");

static struct proc_dir_entry* proc_dir;
static struct proc_dir_entry* control_entry;
static struct proc_dir_entry* monitor_entry;

/**
 * Initializes the syscall monitor module.
 *
 * Creates the `/proc/syscall_monitor` directory and adds `control` and
 * `monitor` entries, each with appropriate `proc_ops` handlers. Logs success or
 * error messages.
 *
 * @return 0 on success, or a negative error code (e.g., -ENOMEM) on failure.
 */
static int __init syscall_monitor_init(void)
{
	int err;
	err = syscall_buffer_init();

	if (err) {
		pr_err("syscall_monitor: failed to initialize syscall buffer\n");

		return err;
	}

	proc_dir = proc_mkdir(PROC_DIRNAME, NULL);

	if (!proc_dir) {
		pr_err("syscall_monitor: failed to create /proc/%s\n", PROC_DIRNAME);
		syscall_buffer_cleanup();

		return -ENOMEM;
	}

#ifdef USE_OLD_PROC_OPS
    control_entry = proc_create(CONTROL_FILENAME, 0666, proc_dir,
                                &syscall_monitor_control_fops);
    monitor_entry = proc_create(MONITOR_FILENAME, 0444, proc_dir,
                                &syscall_monitor_monitor_fops);
#else
    control_entry = proc_create(CONTROL_FILENAME, 0666, proc_dir,
                                &syscall_monitor_control_ops);
    monitor_entry = proc_create(MONITOR_FILENAME, 0444, proc_dir,
                                &syscall_monitor_monitor_ops);
#endif

	if (!control_entry || !monitor_entry) {
		pr_err("syscall_monitor: failed to create proc entries\n");
		if (control_entry) proc_remove(control_entry);
		if (proc_dir) proc_remove(proc_dir);

		syscall_buffer_cleanup();

		return -ENOMEM;
	}

	err = syscall_hooks_init();

	if (err) {
		pr_err("syscall_monitor: failed to initialize syscall hooks\n");
		if (monitor_entry) proc_remove(monitor_entry);
		if (control_entry) proc_remove(control_entry);
		if (proc_dir) proc_remove(proc_dir);

		syscall_buffer_cleanup();

		return err;
	}

	pr_info("syscall_monitor: module loaded, /proc/%s/{%s,%s} created\n",
			PROC_DIRNAME, CONTROL_FILENAME, MONITOR_FILENAME);

	return 0;
}

/**
 * Cleans up the syscall monitor module.
 *
 * Removes `/proc/syscall_monitor` and its `control` and `monitor` entries.
 * Cleans up syscall hooks before removing procfs entries.
 */
static void __exit syscall_monitor_exit(void)
{
	syscall_hooks_cleanup();

	if (monitor_entry) proc_remove(monitor_entry);
	if (control_entry) proc_remove(control_entry);
	if (proc_dir) proc_remove(proc_dir);

	syscall_buffer_cleanup();
	pr_info("syscall_monitor: module unloaded\n");
}

module_init(syscall_monitor_init);
module_exit(syscall_monitor_exit);
