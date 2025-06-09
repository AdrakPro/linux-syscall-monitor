#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>

#define TEST_FILE "/tmp/mytest/syscall_test_file"
#define TEST_FILE2 "/tmp/mytest/syscall_test_file2"
#define TEST_DIR "/tmp/mytest/syscall_test_dir"
#define TEST_SYMLINK "/tmp/mytest/syscall_test_symlink"
#define MAX_HANDLE_SIZE 128

struct file_handle_t {
	unsigned int handle_bytes;
	int handle_type;
	unsigned char f_handle[8];
};

int direct_open()
{
	return syscall(SYS_open, TEST_FILE, O_CREAT | O_WRONLY, 0600);
}

char* find_mount_point(int mount_id)
{
	FILE* f = fopen("/proc/self/mountinfo", "r");
	if (!f) return NULL;
	char* line = NULL;
	size_t len = 0;
	char* result = NULL;
	while (getline(&line, &len, f) != -1) {
		int id;
		char mount_root[PATH_MAX], mount_point[PATH_MAX];
		if (sscanf(line, "%d %*d %*s %*s %s %s", &id, mount_root,
				   mount_point) == 3) {
			if (id == mount_id) {
				result = strdup(mount_point);
				break;
			}
		}
	}
	free(line);
	fclose(f);
	return result;
}

static int
my_open_by_handle_at(int mount_fd, struct file_handle* handle, int flags)
{
	return syscall(SYS_open_by_handle_at, mount_fd, handle, flags);
}

int get_file_handle(const char* path,
					struct file_handle** handle,
					int* mount_id)
{
	// Allocate enough space for the largest possible handle
	*handle = malloc(sizeof(struct file_handle) + MAX_HANDLE_SIZE);
	if (!*handle) return -1;
	(*handle)->handle_bytes = MAX_HANDLE_SIZE;

	int ret = name_to_handle_at(AT_FDCWD, path, *handle, mount_id, 0);
	if (ret < 0 && errno == EOVERFLOW) {
		// Kernel tells us how much we need
		size_t needed = (*handle)->handle_bytes;
		free(*handle);
		*handle = malloc(sizeof(struct file_handle) + needed);
		if (!*handle) return -1;
		(*handle)->handle_bytes = needed;
		ret = name_to_handle_at(AT_FDCWD, path, *handle, mount_id, 0);
	}
	return ret;
}

void test_open_family()
{
	printf("\n=== Testing OPEN Family ===\n");

	// open
	int fd_open = direct_open();

	// openat
	int fd = open(TEST_FILE, O_CREAT | O_WRONLY | O_TRUNC, 0644);
	printf("open() returned %d\n", fd);
	close(fd);

	// openat
	fd = openat(AT_FDCWD, TEST_FILE, O_RDONLY);
	printf("openat() returned %d\n", fd);
	close(fd);

	// open_by_handle_at
	struct file_handle* handle = NULL;
	int mount_id;
	int ret = get_file_handle(TEST_FILE, &handle, &mount_id);
	if (ret < 0) {
		printf("name_to_handle_at() failed: %s\n", strerror(errno));
		printf("open_by_handle_at() test skipped (requires CAP_DAC_READ_SEARCH "
			   "or root, and a supported filesystem)\n");
		return;
	}

	char* mount_path = find_mount_point(mount_id);
	if (mount_path) {
		int mfd = open(mount_path, O_PATH);
		if (mfd < 0) {
			printf("open(mount root) failed: %s\n", strerror(errno));
			printf("open_by_handle_at() test skipped\n");
			free(handle);
			return;
		}

		fd = my_open_by_handle_at(mfd, handle, O_RDONLY);
		if (fd < 0) {
			printf("open_by_handle_at() failed: %s\n", strerror(errno));
		} else {
			printf("open_by_handle_at() returned %d\n", fd);
			close(fd);
		}
		close(mfd);
		free(mount_path);
	}

	free(handle);
}

void test_write_family()
{
	printf("\n=== Testing WRITE Family ===\n");

	int fd = open(TEST_FILE, O_WRONLY | O_TRUNC);
	const char* msg = "Test write operations\n";

	// Regular write
	ssize_t ret = write(fd, msg, strlen(msg));
	printf("write() wrote %zd bytes\n", ret);

	// writev
	struct iovec iov = {.iov_base = (void*)msg, .iov_len = strlen(msg)};
	ret = writev(fd, &iov, 1);
	printf("writev() wrote %zd bytes\n", ret);

	// pwrite64
	ret = pwrite(fd, msg, strlen(msg), 0);
	printf("pwrite64() wrote %zd bytes\n", ret);

	// pwritev
	ret = pwritev(fd, &iov, 1, 0);
	printf("pwritev() wrote %zd bytes\n", ret);

	// pwritev2 (Linux specific)
	ret = pwritev2(fd, &iov, 1, 0, 0);
	printf("pwritev2() wrote %zd bytes\n", ret);

	close(fd);
}

void test_chmod_family()
{
	printf("\n=== Testing CHMOD Family ===\n");

	// chmod
	int ret = chmod(TEST_FILE, 0755);
	printf("chmod() returned %d\n", ret);

	// fchmod
	int fd = open(TEST_FILE, O_RDONLY);
	ret = fchmod(fd, 0644);
	printf("fchmod() returned %d\n", ret);
	close(fd);

	// fchmodat
	ret = fchmodat(AT_FDCWD, TEST_FILE, 0755, 0);
	printf("fchmodat() returned %d\n", ret);
}

void test_chown_family()
{
	printf("\n=== Testing CHOWN Family ===\n");
	uid_t uid = getuid();
	gid_t gid = getgid();

	// chown
	int ret = chown(TEST_FILE, uid, gid);
	printf("chown() returned %d\n", ret);

	// lchown
	symlink(TEST_FILE, TEST_SYMLINK);
	ret = lchown(TEST_SYMLINK, uid, gid);
	printf("lchown() returned %d\n", ret);
	unlink(TEST_SYMLINK);

	// fchown
	int fd = open(TEST_FILE, O_RDONLY);
	ret = fchown(fd, uid, gid);
	printf("fchown() returned %d\n", ret);
	close(fd);

	// fchownat
	ret = fchownat(AT_FDCWD, TEST_FILE, uid, gid, 0);
	printf("fchownat() returned %d\n", ret);
}

void test_process_family()
{
	printf("\n=== Testing PROCESS Family ===\n");

	// fork
	pid_t pid = fork();
	if (pid == 0) {
		printf("  fork() child exiting\n");
		_exit(0);
	}
	waitpid(pid, NULL, 0);
	printf("fork() test completed\n");

	// vfork
	pid = vfork();
	if (pid == 0) {
		printf("  vfork() child exiting\n");
		_exit(0);
	}
	waitpid(pid, NULL, 0);
	printf("vfork() test completed\n");

	// execve in a forked child, so parent survives for logging
	pid = fork();
	if (pid == 0) {
		char* argv[] = {"/bin/echo", "execve", "test", NULL};
		char* envp[] = {"TEST=value", NULL};
		printf("Attempting execve...\n");
		execve(argv[0], argv, envp);
		perror("execve failed");
		_exit(1);
	}
	waitpid(pid, NULL, 0);

#ifdef SYS_execveat
	int dfd = open("/bin", O_RDONLY | O_DIRECTORY);
	if (dfd >= 0) {
		pid = fork();
		if (pid == 0) {
			char* argv2[] = {"echo", "execveat", "test", NULL};
			char* envp2[] = {"TEST=value", NULL};
			printf("Attempting execveat...\n");
			syscall(SYS_execveat, dfd, "echo", argv2, envp2, 0);
			perror("execveat failed");
			_exit(1);
		}
		waitpid(pid, NULL, 0);
		close(dfd);
	} else {
		printf("open(/bin) for execveat failed: %s\n", strerror(errno));
	}
#else
	printf("execveat() test skipped (SYS_execveat not defined)\n");
#endif
}

void setup()
{
	if (mkdir(TEST_DIR, 0755) && errno != EEXIST) perror("mkdir");
	int fd = creat(TEST_FILE, 0644);
	if (fd < 0)
		perror("creat TEST_FILE");
	else
		close(fd);
	fd = creat(TEST_FILE2, 0644);
	if (fd < 0)
		perror("creat TEST_FILE2");
	else
		close(fd);
}

void cleanup()
{
	unlink(TEST_FILE);
	unlink(TEST_FILE2);
	unlink(TEST_SYMLINK);
	rmdir(TEST_DIR);
}

int main()
{
	setup();

	test_open_family();
	test_write_family();
	test_chmod_family();
	test_chown_family();
	test_process_family();

	cleanup();
	return 0;
}
