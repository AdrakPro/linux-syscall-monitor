#ifndef __SYSCALL_HOOKS_H__
#define __SYSCALL_HOOKS_H__

#include "command_handler.h"
#include "ftrace_helper.h"

#define SYSCALL_LEVEL_1 1
#define SYSCALL_LEVEL_2 2
#define SYSCALL_LEVEL_3 3

int syscall_hooks_init(void);
void syscall_hooks_cleanup(void);
void log_syscall(const char* syscall,
				 int level,
				 const char* proc_exe,
				 const char* target_file);
void log_process_syscall(const char* syscall, int level, const char* proc_exe);

#endif /* __SYSCALL_HOOKS_H__ */
