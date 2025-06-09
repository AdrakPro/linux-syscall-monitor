/**
 * syscall_hooks.c - Linux kernel module for monitoring file-related syscalls
 *
 * This module uses ftrace to hook into various file-related system calls
 * and logs their usage including the process executable path and target file
 * path.
 */

#include "syscall_hooks.h"
#include "blocklist.h"
#include "syscall_buffer.h"
#include <linux/dcache.h>
#include <linux/fdtable.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/path.h>
#include <linux/sched.h>
#include <linux/uaccess.h>
#include <linux/version.h>

extern bool logging_enabled;
extern int syscall_level;

/* ============================================================================
 * HELPER FUNCTIONS
 * ============================================================================
 */

/**
 * get_process_exe_path - Get the executable path of the current process
 * @buf: Buffer to store the path
 * @buflen: Length of the buffer
 *
 * Retrieves the executable path of the current process and stores it in the
 * provided buffer. If the path cannot be determined, "unknown" is stored.
 */
static void get_process_exe_path(char* buf, size_t buflen)
{
	struct file* exe_file = NULL;
	struct mm_struct* mm = current->mm;
	char* path;

	if (mm && mm->exe_file) {
		exe_file = mm->exe_file;
		path = d_path(&exe_file->f_path, buf, buflen);

		if (IS_ERR(path))
			snprintf(buf, buflen, "unknown");
		else
			snprintf(buf, buflen, "%s", path);
	} else {
		snprintf(buf, buflen, "unknown");
	}
	buf[buflen - 1] = '\0';
}

/**
 * get_filename_from_user - Copy filename from user space to kernel space
 * @user_filename: Pointer to filename in user space
 * @buf: Buffer in kernel space to copy the filename to
 * @buflen: Length of the buffer
 *
 * Safely copies a filename from user space to the kernel space buffer.
 * If the copy fails, "unknown" is stored in the buffer.
 */
static void get_filename_from_user(const char __user* user_filename,
								   char* buf,
								   size_t buflen)
{
	if (strncpy_from_user(buf, user_filename, buflen) < 0)
		snprintf(buf, buflen, "unknown");

	buf[buflen - 1] = '\0';
}

/**
 * get_path_from_fd - Get the file path from a file descriptor
 * @fd: File descriptor to get the path from
 * @buf: Buffer to store the path
 * @buflen: Length of the buffer
 *
 * Retrieves the file path associated with the given file descriptor and
 * stores it in the provided buffer. If the path cannot be determined,
 * "unknown" is stored.
 */
static void get_path_from_fd(int fd, char* buf, size_t buflen)
{
	struct file* file;
	struct path path;
	char* path_str;

	// Get the file structure from the file descriptor
	file = fget(fd);
	if (!file) {
		snprintf(buf, buflen, "unknown");
		return;
	}

	path = file->f_path;
	path_get(&path);
	path_str = d_path(&path, buf, buflen);
	if (IS_ERR(path_str))
		snprintf(buf, buflen, "unknown");
	else
		snprintf(buf, buflen, "%s", path_str);

	path_put(&path);
	fput(file);
	buf[buflen - 1] = '\0';
}

static bool is_kernel_log(const char* exe_path, const char* file_path)
{
	static const char* ignore_paths[] = {
		// Filepaths
		"/dev/kmsg", "/proc/kmsg", "/proc/syscall_monitor",
		"/proc/syscall_monitor/control", "/proc/syscall_monitor/monitor",
		"/var/log/kern.log", "/var/log/syslog",
		// Exe
		"/usr/bin/dmesg", "/bin/dmesg", "/usr/sbin/rsyslogd",
		// For showcase purpose (temporary)
		"/usr/bin/cat", "anon_inode:[eventfd]",
		"/snap/firefox/6198/usr/lib/firefox/firefox",
		"/usr/lib/systemd/systemd-journald", "/usr/bin/Xwayland", "/dev/tty", "/dev/pts/2", "/dev/pts/1", "/dev/pts/0",
		"/opt/VBoxGuestAdditions-7.0.26/bin/VBoxClient", "/lib/systemd/systemd-journald", "/usr/lib/xorg/Xorg",
		"/usr/libexec/gnome-terminal-server", NULL};

	const char** p;
	for (p = ignore_paths; *p; p++) {
		if (exe_path && strcmp(exe_path, *p) == 0) return true;
		if (file_path && strcmp(file_path, *p) == 0) return true;
	}

	// Ignore kernel threads (marked as "unknown")
	if (exe_path && strcmp(exe_path, "unknown") == 0) return true;

	return false;
}

static inline void should_log_syscall(const char* syscall,
									  int required_level,
									  const char* exe_path,
									  const char* file_path)
{
	if (is_exe_blocked(exe_path) || is_kernel_log(exe_path, file_path)) return;

	if (logging_enabled && syscall_level >= required_level)
		log_syscall(syscall, required_level, exe_path, file_path);
}

static inline void should_log_process_syscall(const char* syscall,
											  int required_level,
											  const char* exe_path)
{
	if (is_exe_blocked(exe_path)) return;

	if (logging_enabled && syscall_level >= required_level)
		log_process_syscall(syscall, required_level, exe_path);
}

/* ============================================================================
 * OPEN SYSCALL HOOKS (LEVEL 1)
 * ============================================================================
 */

/**
 * Common macro for implementing open-family syscall hooks
 * Each hook follows the same pattern:
 * 1. Check if logging is enabled, syscall level is appropriate and if it's path
 * to executable is not blocked
 * 2. Get the process and file paths
 * 3. Log the syscall
 * 4. Call the original syscall function
 */

#define PATH_BUFFER_SIZE 128

#define IMPLEMENT_HOOK(name, path_getter, level)                               \
	static asmlinkage ssize_t hook_##name(const struct pt_regs* regs)          \
	{                                                                          \
		char exe_path[PATH_BUFFER_SIZE];                                       \
		char file_path[PATH_BUFFER_SIZE];                                      \
		get_process_exe_path(exe_path, sizeof(exe_path));                      \
		path_getter;                                                           \
		should_log_syscall("sys_" #name, level, exe_path, file_path);          \
		return orig_##name(regs);                                              \
	}

#define IMPLEMENT_HOOK_NO_PTREGS(name, signature, path_getter, level, args)    \
	static asmlinkage ssize_t hook_##name signature                            \
	{                                                                          \
		char exe_path[PATH_BUFFER_SIZE];                                       \
		char file_path[PATH_BUFFER_SIZE];                                      \
		get_process_exe_path(exe_path, sizeof(exe_path));                      \
		path_getter;                                                           \
		should_log_syscall("sys_" #name, level, exe_path, file_path);          \
		return orig_##name args;                                               \
	}

#ifdef PTREGS_SYSCALL_STUBS
static asmlinkage long (*orig_open)(const struct pt_regs*);
IMPLEMENT_HOOK(open,
			   get_filename_from_user((const char __user*)regs->di,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_openat)(const struct pt_regs*);
IMPLEMENT_HOOK(openat,
			   get_filename_from_user((const char __user*)regs->si,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_open_by_handle_at)(const struct pt_regs*);
IMPLEMENT_HOOK(open_by_handle_at,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)
#else
static asmlinkage long (*orig_open)(const char __user* filename,
									int flags,
									umode_t mode);
IMPLEMENT_HOOK_NO_PTREGS(open,
						 (const char __user* filename, int flags, umode_t mode),
						 get_filename_from_user(filename,
												file_path,
												sizeof(file_path)),
						 SYSCALL_LEVEL_1,
						 (filename, flags, mode))

static asmlinkage long (*orig_openat)(int dfd,
									  const char __user* filename,
									  int flags,
									  umode_t mode);
IMPLEMENT_HOOK_NO_PTREGS(
	openat,
	(int dfd, const char __user* filename, int flags, umode_t mode),
	get_filename_from_user(filename, file_path, sizeof(file_path)),
	SYSCALL_LEVEL_1,
	(dfd, filename, flags, mode))

static asmlinkage long (*orig_open_by_handle_at)(
	int mountdirfd,
	struct file_handle __user* handle,
	int flags);
IMPLEMENT_HOOK_NO_PTREGS(
	open_by_handle_at,
	(int mountdirfd, struct file_handle __user* handle, int flags),
	get_path_from_fd(mountdirfd, file_path, sizeof(file_path)),
	SYSCALL_LEVEL_1,
	(mountdirfd, handle, flags))
#endif
/* ============================================================================
 * WRITE SYSCALL HOOKS (LEVEL 1)
 * ============================================================================
 */
#ifdef PTREGS_SYSCALL_STUBS
static asmlinkage long (*orig_write)(const struct pt_regs*);
IMPLEMENT_HOOK(write,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_writev)(const struct pt_regs*);
IMPLEMENT_HOOK(writev,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_pwrite64)(const struct pt_regs*);
IMPLEMENT_HOOK(pwrite64,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_pwritev)(const struct pt_regs*);
IMPLEMENT_HOOK(pwritev,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)

static asmlinkage long (*orig_pwritev2)(const struct pt_regs*);
IMPLEMENT_HOOK(pwritev2,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_1)
#else
static asmlinkage long (*orig_write)(unsigned int fd,
									 const char __user* buf,
									 size_t count);
IMPLEMENT_HOOK_NO_PTREGS(write,
						 (unsigned int fd,
						  const char __user* buf,
						  size_t count),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_1,
						 (fd, buf, count))

static asmlinkage long (*orig_writev)(unsigned long fd,
									  const struct iovec __user* vec,
									  unsigned long vlen);
IMPLEMENT_HOOK_NO_PTREGS(writev,
						 (unsigned long fd,
						  const struct iovec __user* vec,
						  unsigned long vlen),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_1,
						 (fd, vec, vlen))

static asmlinkage long (*orig_pwrite64)(unsigned int fd,
										const char __user* buf,
										size_t count,
										loff_t pos);
IMPLEMENT_HOOK_NO_PTREGS(
	pwrite64,
	(unsigned int fd, const char __user* buf, size_t count, loff_t pos),
	get_path_from_fd(fd, file_path, sizeof(file_path)),
	SYSCALL_LEVEL_1,
	(fd, buf, count, pos))

static asmlinkage long (*orig_pwritev)(unsigned long fd,
									   const struct iovec __user* vec,
									   unsigned long vlen,
									   unsigned long pos_l,
									   unsigned long pos_h);
IMPLEMENT_HOOK_NO_PTREGS(pwritev,
						 (unsigned long fd,
						  const struct iovec __user* vec,
						  unsigned long vlen,
						  unsigned long pos_l,
						  unsigned long pos_h),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_1,
						 (fd, vec, vlen, pos_l, pos_h))

static asmlinkage long (*orig_pwritev2)(unsigned long fd,
										const struct iovec __user* vec,
										unsigned long vlen,
										unsigned long pos_l,
										unsigned long pos_h,
										int flags);
IMPLEMENT_HOOK_NO_PTREGS(pwritev2,
						 (unsigned long fd,
						  const struct iovec __user* vec,
						  unsigned long vlen,
						  unsigned long pos_l,
						  unsigned long pos_h,
						  int flags),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_1,
						 (fd, vec, vlen, pos_l, pos_h, flags))
#endif
/* ============================================================================
 * CHOWN SYSCALL HOOKS (LEVEL 2)
 * ============================================================================
 */
#ifdef PTREGS_SYSCALL_STUBS
static asmlinkage long (*orig_chown)(const struct pt_regs*);
IMPLEMENT_HOOK(chown,
			   get_filename_from_user((const char __user*)regs->di,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_2)

static asmlinkage long (*orig_lchown)(const struct pt_regs*);
IMPLEMENT_HOOK(lchown,
			   get_filename_from_user((const char __user*)regs->di,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_2)

static asmlinkage long (*orig_fchown)(const struct pt_regs*);
IMPLEMENT_HOOK(fchown,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_2)

static asmlinkage long (*orig_fchownat)(const struct pt_regs*);
IMPLEMENT_HOOK(fchownat,
			   get_filename_from_user((const char __user*)regs->si,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_2)
#else
static asmlinkage long (*orig_chown)(const char __user* filename,
									 uid_t user,
									 gid_t group);
IMPLEMENT_HOOK_NO_PTREGS(chown,
						 (const char __user* filename, uid_t user, gid_t group),
						 get_filename_from_user(filename,
												file_path,
												sizeof(file_path)),
						 SYSCALL_LEVEL_2,
						 (filename, user, group))

static asmlinkage long (*orig_lchown)(const char __user* filename,
									  uid_t user,
									  gid_t group);
IMPLEMENT_HOOK_NO_PTREGS(lchown,
						 (const char __user* filename, uid_t user, gid_t group),
						 get_filename_from_user(filename,
												file_path,
												sizeof(file_path)),
						 SYSCALL_LEVEL_2,
						 (filename, user, group))

static asmlinkage long (*orig_fchown)(unsigned int fd, uid_t user, gid_t group);
IMPLEMENT_HOOK_NO_PTREGS(fchown,
						 (unsigned int fd, uid_t user, gid_t group),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_2,
						 (fd, user, group))

static asmlinkage long (*orig_fchownat)(int dfd,
										const char __user* filename,
										uid_t user,
										gid_t group,
										int flag);
IMPLEMENT_HOOK_NO_PTREGS(
	fchownat,
	(int dfd, const char __user* filename, uid_t user, gid_t group, int flag),
	get_filename_from_user(filename, file_path, sizeof(file_path)),
	SYSCALL_LEVEL_2,
	(dfd, filename, user, group, flag))
#endif
/* ============================================================================
 * CHMOD SYSCALL HOOKS (LEVEL 2)
 * ============================================================================
 */
#ifdef PTREGS_SYSCALL_STUBS
static asmlinkage long (*orig_chmod)(const struct pt_regs*);
IMPLEMENT_HOOK(chmod,
			   get_filename_from_user((const char __user*)regs->di,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_2)

static asmlinkage long (*orig_fchmod)(const struct pt_regs*);
IMPLEMENT_HOOK(fchmod,
			   get_path_from_fd((int)regs->di, file_path, sizeof(file_path)),
			   SYSCALL_LEVEL_2)

static asmlinkage long (*orig_fchmodat)(const struct pt_regs*);
IMPLEMENT_HOOK(fchmodat,
			   get_filename_from_user((const char __user*)regs->si,
									  file_path,
									  sizeof(file_path)),
			   SYSCALL_LEVEL_2)
#else
static asmlinkage long (*orig_chmod)(const char __user* filename, umode_t mode);
IMPLEMENT_HOOK_NO_PTREGS(chmod,
						 (const char __user* filename, umode_t mode),
						 get_filename_from_user(filename,
												file_path,
												sizeof(file_path)),
						 SYSCALL_LEVEL_2,
						 (filename, mode))

static asmlinkage long (*orig_fchmod)(unsigned int fd, umode_t mode);
IMPLEMENT_HOOK_NO_PTREGS(fchmod,
						 (unsigned int fd, umode_t mode),
						 get_path_from_fd(fd, file_path, sizeof(file_path)),
						 SYSCALL_LEVEL_2,
						 (fd, mode))

static asmlinkage long (*orig_fchmodat)(int dfd,
										const char __user* filename,
										umode_t mode,
										int flags);
IMPLEMENT_HOOK_NO_PTREGS(
	fchmodat,
	(int dfd, const char __user* filename, umode_t mode, int flags),
	get_filename_from_user(filename, file_path, sizeof(file_path)),
	SYSCALL_LEVEL_2,
	(dfd, filename, mode, flags))
#endif

/* ============================================================================
 * PROCESS SYSCALL HOOKS (LEVEL 3)
 * ============================================================================
 */
#ifdef PTREGS_SYSCALL_STUBS
static asmlinkage long (*orig_fork)(const struct pt_regs*);
static asmlinkage long hook_fork(const struct pt_regs* regs)
{
	char exe_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));

	should_log_process_syscall("sys_fork", SYSCALL_LEVEL_3, exe_path);

	if (is_exe_blocked(exe_path)) {
		pr_info("syscall_monitor: blocked fork from %s\n", exe_path);

		return -EACCES;
	}

	return orig_fork(regs);
}

static asmlinkage long (*orig_vfork)(const struct pt_regs*);
static asmlinkage long hook_vfork(const struct pt_regs* regs)
{
	char exe_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));

	should_log_process_syscall("sys_vfork", SYSCALL_LEVEL_3, exe_path);

	if (is_exe_blocked(exe_path)) {
		pr_info("syscall_monitor: blocked vfork from %s\n", exe_path);

		return -EACCES;
	}

	return orig_vfork(regs);
}

static asmlinkage long (*orig_execve)(const struct pt_regs*);
static asmlinkage long hook_execve(const struct pt_regs* regs)
{
	char exe_path[PATH_BUFFER_SIZE];
	char file_path[PATH_BUFFER_SIZE];
	const char __user* filename = (const char __user*)regs->di;

	// Get current exe path BEFORE accessing user-space memory
	get_process_exe_path(exe_path, sizeof(exe_path));

	// Safely copy filename from user-space
	if (strncpy_from_user(file_path, filename, sizeof(file_path)) < 0)
		strncpy(file_path, "unknown", sizeof(file_path));

	file_path[sizeof(file_path) - 1] = '\0';

	should_log_syscall("sys_execve", SYSCALL_LEVEL_3, exe_path, file_path);

	if (is_exe_blocked(file_path)) {
		pr_info("syscall_monitor: blocked execution of %s by %s\n", file_path,
				exe_path);

		return -EACCES;
	}

	return orig_execve(regs);
}

static asmlinkage long (*orig_execveat)(const struct pt_regs*);
static asmlinkage long hook_execveat(const struct pt_regs* regs)
{
	char exe_path[PATH_BUFFER_SIZE];
	char file_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));
	get_filename_from_user((const char* __user)regs->si, file_path,
						   sizeof(file_path));

	should_log_syscall("sys_execveat", SYSCALL_LEVEL_3, exe_path, file_path);

	if (is_exe_blocked(file_path)) {
		pr_info("syscall_monitor: blocked execution of %s by %s\n", file_path,
				exe_path);

		return -EACCES;
	}

	return orig_execveat(regs);
}
#else
static asmlinkage long (*orig_fork)(void);
static asmlinkage long hook_fork(void)
{
	char exe_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));

	should_log_process_syscall("sys_fork", SYSCALL_LEVEL_3, exe_path);

	if (is_exe_blocked(exe_path)) {
		pr_info("syscall_monitor: blocked fork from %s\n", exe_path);

		return -EACCES;
	}

	return orig_fork();
}

static asmlinkage long (*orig_vfork)(void);
static asmlinkage long hook_vfork(void)
{
	char exe_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));

	should_log_process_syscall("sys_vfork", SYSCALL_LEVEL_3, exe_path);

	if (is_exe_blocked(exe_path)) {
		pr_info("syscall_monitor: blocked vfork from %s\n", exe_path);

		return -EACCES;
	}

	return orig_vfork();
}

static asmlinkage long (*orig_execve)(const char __user* filename,
									  const char __user* const __user* argv,
									  const char __user* const __user* envp);
static asmlinkage long hook_execve(const char __user* filename,
								   const char __user* const __user* argv,
								   const char __user* const __user* envp)
{
	char exe_path[PATH_BUFFER_SIZE];
	char file_path[PATH_BUFFER_SIZE];

	// Get current exe path before accessing user-space memory
	get_process_exe_path(exe_path, sizeof(exe_path));

	// Safely copy filename from user-space
	if (strncpy_from_user(file_path, filename, sizeof(file_path)) < 0)
		strncpy(file_path, "unknown", sizeof(file_path));

	file_path[sizeof(file_path) - 1] = '\0';

	should_log_syscall("sys_execve", SYSCALL_LEVEL_3, exe_path, file_path);

	if (is_exe_blocked(file_path)) {
		pr_info("syscall_monitor: blocked execution of %s by %s\n", file_path,
				exe_path);

		return -EACCES;
	}

	return orig_execve(filename, argv, envp);
}

static asmlinkage long (*orig_execveat)(int fd,
										const char __user* filename,
										const char __user* const __user* argv,
										const char __user* const __user* envp,
										int flags);
static asmlinkage long hook_execveat(int fd,
									 const char __user* filename,
									 const char __user* const __user* argv,
									 const char __user* const __user* envp,
									 int flags)
{
	char exe_path[PATH_BUFFER_SIZE];
	char file_path[PATH_BUFFER_SIZE];
	get_process_exe_path(exe_path, sizeof(exe_path));
	get_filename_from_user(filename, file_path, sizeof(file_path));

	should_log_syscall("sys_execveat", SYSCALL_LEVEL_3, exe_path, file_path);

	if (is_exe_blocked(file_path)) {
		pr_info("syscall_monitor: blocked execution of %s by %s\n", file_path,
				exe_path);

		return -EACCES;
	}

	return orig_execveat(fd, filename, argv, envp, flags);
}

#endif
/* ============================================================================
 * HOOK CONFIGURATION
 * ============================================================================
 */
/**
 * Array of syscall hooks to be installed
 * Each entry specifies the name of the syscall to hook, the hook function,
 * and a pointer to store the original syscall function.
 */
static struct ftrace_hook monitored_syscall_hooks[] = {
#ifdef PTREGS_SYSCALL_STUBS
	HOOK("__x64_sys_open", hook_open, &orig_open),
	HOOK("__x64_sys_openat", hook_openat, &orig_openat),
	HOOK("__x64_sys_open_by_handle_at",
		 hook_open_by_handle_at,
		 &orig_open_by_handle_at),
	HOOK("__x64_sys_write", hook_write, &orig_write),
	HOOK("__x64_sys_writev", hook_writev, &orig_writev),
	HOOK("__x64_sys_pwrite64", hook_pwrite64, &orig_pwrite64),
	HOOK("__x64_sys_pwritev", hook_pwritev, &orig_pwritev),
	HOOK("__x64_sys_pwritev2", hook_pwritev2, &orig_pwritev2),

	HOOK("__x64_sys_chown", hook_chown, &orig_chown),
	HOOK("__x64_sys_lchown", hook_lchown, &orig_lchown),
	HOOK("__x64_sys_fchown", hook_fchown, &orig_fchown),
	HOOK("__x64_sys_fchownat", hook_fchownat, &orig_fchownat),
	HOOK("__x64_sys_chmod", hook_chmod, &orig_chmod),
	HOOK("__x64_sys_fchmod", hook_fchmod, &orig_fchmod),
	HOOK("__x64_sys_fchmodat", hook_fchmodat, &orig_fchmodat),

	HOOK("__x64_sys_fork", hook_fork, &orig_fork),
	HOOK("__x64_sys_vfork", hook_vfork, &orig_vfork),
	HOOK("__x64_sys_execve", hook_execve, &orig_execve),
	HOOK("__x64_sys_execveat", hook_execveat, &orig_execveat),
#else
	HOOK("sys_open", hook_open, &orig_open),
	HOOK("sys_openat", hook_openat, &orig_openat),
	HOOK("sys_open_by_handle_at",
		 hook_open_by_handle_at,
		 &orig_open_by_handle_at),
	HOOK("sys_write", hook_write, &orig_write),
	HOOK("sys_writev", hook_writev, &orig_writev),
	HOOK("sys_pwrite64", hook_pwrite64, &orig_pwrite64),
	HOOK("sys_pwritev", hook_pwritev, &orig_pwritev),
	HOOK("sys_pwritev2", hook_pwritev2, &orig_pwritev2),

	HOOK("sys_chown", hook_chown, &orig_chown),
	HOOK("sys_lchown", hook_lchown, &orig_lchown),
	HOOK("sys_fchown", hook_fchown, &orig_fchown),
	HOOK("sys_fchownat", hook_fchownat, &orig_fchownat),
	HOOK("sys_chmod", hook_chmod, &orig_chmod),
	HOOK("sys_fchmod", hook_fchmod, &orig_fchmod),
	HOOK("sys_fchmodat", hook_fchmodat, &orig_fchmodat),

	HOOK("sys_fork", hook_fork, &orig_fork),
	HOOK("sys_vfork", hook_vfork, &orig_vfork),
	HOOK("sys_execve", hook_execve, &orig_execve),
	HOOK("sys_execveat", hook_execveat, &orig_execveat),
#endif
};

/* ============================================================================
 * INITIALIZATION AND CLEANUP
 * ============================================================================
 */

/**
 * syscall_hooks_init - Initialize the syscall hooks
 *
 * Installs all the syscall hooks defined in the syscall_hooks array.
 * Returns 0 on success, negative error code on failure.
 */
int syscall_hooks_init(void)
{
    int err = fh_install_hooks(monitored_syscall_hooks,
                               ARRAY_SIZE(monitored_syscall_hooks));
    if (err) {
        pr_err("syscall_monitor: failed to install syscall hooks: %d\n", err);
        return err;
    }

    pr_info("syscall_monitor: syscall hooks installed\n");
    return 0;
}

/**
 * syscall_hooks_cleanup - Clean up the syscall hooks
 *
 * Removes all the syscall hooks that were installed.
 */
void syscall_hooks_cleanup(void)
{
    fh_remove_hooks(monitored_syscall_hooks,
                    ARRAY_SIZE(monitored_syscall_hooks));
    pr_info("syscall_monitor: Syscall hooks removed\n");
}

/**
 * log_syscall - Log a syscall event
 * @syscall: Name of the syscall
 * @level: Logging level
 * @proc_exe: Path to the process executable
 * @target_file: Target file path
 *
 * Logs information about a syscall event to the kernel log.
 */
void log_syscall(const char* syscall,
				 int level,
				 const char* proc_exe,
				 const char* target_file)
{
	struct syscall_record rec;
	snprintf(rec.data, MAX_SYSCALL_RECORD_LEN,
			 "[%s/%d]: proc_exe=\"%s\" target_file=\"%s\"\n", syscall, level,
			 proc_exe, target_file);
	syscall_buffer_write(&rec);
	pr_info("[%s/%d]: proc_exe=\"%s\" target_file=\"%s\"\n", syscall, level,
			proc_exe, target_file);
}

void log_process_syscall(const char* syscall, int level, const char* proc_exe)
{
	struct syscall_record rec;
	snprintf(rec.data, MAX_SYSCALL_RECORD_LEN, "[%s/%d]: proc_exe=\"%s\"\n",
			 syscall, level, proc_exe);
	syscall_buffer_write(&rec);
	pr_info("[%s/%d]: proc_exe=\"%s\"\n", syscall, level, proc_exe);
}
