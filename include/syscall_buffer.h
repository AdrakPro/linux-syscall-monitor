#ifndef __SYSCALL_BUFFER_H__
#define __SYSCALL_BUFFER_H__

#include <linux/types.h>

#define MAX_SYSCALL_RECORD_LEN 384
// Buffer size should be a power of 2 (for optimization purposes)
#define SYSCALL_BUFFER_SIZE 8192

struct syscall_record {
	char data[MAX_SYSCALL_RECORD_LEN];
};

int syscall_buffer_init(void);
void syscall_buffer_cleanup(void);
int syscall_buffer_read(struct syscall_record* record);
int syscall_buffer_write(const struct syscall_record* record);

#endif /* __SYSCALL_BUFFER_H__ */
