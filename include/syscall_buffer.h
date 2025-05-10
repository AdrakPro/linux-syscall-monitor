#ifndef _SYSCALL_BUFFER_H_
#define _SYSCALL_BUFFER_H_

#include <linux/types.h>

#define MAX_SYSCALL_RECORD_LEN 512

/**
 * Represents a syscall record.
 *
 * This structure is used to store information about a single system call event.
 * The `data` field contains the serialized details of the syscall, with a maximum
 * length defined by `MAX_SYSCALL_RECORD_LEN`.
 */
struct syscall_record {
    char data[MAX_SYSCALL_RECORD_LEN];
};

/**
 * Reads a syscall record from the buffer.
 *
 * @param rec Pointer to a `struct syscall_record` where the data will be written.
 * @return Number of records written (0 if none available), or a negative value on error.
 *         The function blocks if no new data is available.
 */
int syscall_buffer_read(struct syscall_record* rec);

#endif
