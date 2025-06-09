#ifndef __FTRACE_HOOK_H__
#define __FTRACE_HOOK_H__

#include <linux/ftrace.h>
#include <linux/kprobes.h>
#include <linux/version.h>

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 7, 0)
#define FTRACE_OPS_FL_RECURSION 0
#elif LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0)
#define FTRACE_OPS_FL_RECURSION FTRACE_OPS_FL_RECURSION_SAFE
#else
#define FTRACE_OPS_FL_RECURSION FTRACE_OPS_FL_RECURSION // use kernel's flag
#endif

#if defined(CONFIG_X86_64) && (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 17, 0))
#define PTREGS_SYSCALL_STUBS 1
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 7, 0)
#define KPROBE_LOOKUP 1
#endif

#define HOOK(_name, _hook, _orig)                                                                  \
	{                                                                                              \
		.name = (_name), .function = (_hook), .original = (_orig)                                  \
	}

#define USE_FENTRY_OFFSET 0
#if !USE_FENTRY_OFFSET
#pragma GCC optimize("-fno-optimize-sibling-calls")
#endif

struct ftrace_hook {
	const char* name;
	void* function;
	void* original;
	unsigned long address;
	struct ftrace_ops ops;
};

int fh_install_hook(struct ftrace_hook* hook);
void fh_remove_hook(struct ftrace_hook* hook);
int fh_install_hooks(struct ftrace_hook* hooks, size_t count);
void fh_remove_hooks(struct ftrace_hook* hooks, size_t count);

#endif /* __FTRACE_HOOK_H__ */
