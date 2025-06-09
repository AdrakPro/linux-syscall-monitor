#ifndef __COMMAND_HANDLER_H__
#define __COMMAND_HANDLER_H__

#include <linux/proc_fs.h>
#include <linux/version.h>

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
#define USE_OLD_PROC_OPS
#endif

extern bool logging_enabled;
extern int syscall_level;

#ifdef USE_OLD_PROC_OPS
/* For kernels < 5.6 use file_operations */
extern const struct file_operations syscall_monitor_control_fops;
extern const struct file_operations syscall_monitor_monitor_fops;
#else
/* For kernels >= 5.6 use proc_ops */
extern struct proc_ops syscall_monitor_control_ops;
extern struct proc_ops syscall_monitor_monitor_ops;
#endif

ssize_t monitor_read(struct file* file,
                     char __user* buffer,
                     size_t count,
                     loff_t* ppos);
ssize_t control_write(struct file* file,
                      const char __user* buffer,
                      size_t count,
                      loff_t* ppos);
ssize_t
control_read(struct file* file, char __user* buf, size_t count, loff_t* ppos);

#endif /* __COMMAND_HANDLER_H__ */
