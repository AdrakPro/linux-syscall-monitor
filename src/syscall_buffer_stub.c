#include "syscall_buffer.h"

#include <linux/jiffies.h>
#include <linux/string.h>
#include <linux/kernel.h>

int syscall_buffer_read(struct syscall_record* out)
{
    if (!out)
        return -EINVAL;

    snprintf(out->data, MAX_SYSCALL_RECORD_LEN,
        "Stub syscall event %llu at jiffies=%lu\n",
        (unsigned long long)0, jiffies);

    return strlen(out->data);
}
