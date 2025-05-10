#ifndef _COMMAND_HANDLER_H_
#define _COMMAND_HANDLER_H_

#include <linux/proc_fs.h>

/**
 * proc_ops structure for the `/proc/syscallmon` entry.
 *
 * - `proc_read`: Handles reading from the procfs entry. It retrieves syscall records
 *   from the buffer and copies them to the user space.
 * - `proc_write`: Handles writing to the procfs entry. It processes commands such as
 *   enabling/disabling logging, setting syscall levels, and managing the blocklist.
 */
extern struct proc_ops syscallmon_proc_ops;

#endif
