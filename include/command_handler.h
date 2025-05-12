#ifndef _COMMAND_HANDLER_H_
#define _COMMAND_HANDLER_H_

#include <linux/proc_fs.h>

/**
 * proc_ops structure for `/proc/syscall_monitor/control`.
 *
 * - `proc_read`: One-time read showing current logging state and syscall level.
 * - `proc_write`: Accepts commands to control logging, set syscall level, or manage the blocklist.
 */
extern struct proc_ops syscall_monitor_control_ops;

/**
 * proc_ops structure for `/proc/syscall_monitor/monitor`.
 *
 * - `proc_read`: Returns one syscall monitoring record per read from the buffer.
 *                Returns 0 if already read or no data available.
 * - `proc_write`: Not implemented.
 */
extern struct proc_ops syscall_monitor_monitor_ops;

#endif
