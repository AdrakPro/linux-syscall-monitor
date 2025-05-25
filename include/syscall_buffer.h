#ifndef _SYSCALL_BUFFER_H_
#define _SYSCALL_BUFFER_H_

#include <linux/types.h>

#define MAX_SYSCALL_RECORD_LEN 512
#define SYSCALL_BUFFER_SIZE 1024

struct syscall_record {
	char data[MAX_SYSCALL_RECORD_LEN];
};

int syscall_buffer_init(void);

void syscall_buffer_cleanup(void);

int syscall_buffer_read(struct syscall_record* record);

int syscall_buffer_write(const struct syscall_record* record);

#endif /* _SYSCALL_BUFFER_H_ */
