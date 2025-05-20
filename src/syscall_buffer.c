#include "syscall_buffer.h"

#include <linux/spinlock.h>
#include <linux/slab.h>

/* Circular buffer */
static struct {
	struct syscall_record* records;
	unsigned int head;
	unsigned int tail;
	spinlock_t lock;
} syscall_buffer;

int syscall_buffer_init(void)
{
	syscall_buffer.records = kmalloc(sizeof(struct syscall_record) * SYSCALL_BUFFER_SIZE, GFP_KERNEL);
	if (!syscall_buffer.records)
		return -ENOMEM;

	syscall_buffer.head = 0;
	syscall_buffer.tail = 0;
	spin_lock_init(&syscall_buffer.lock);

	return 0;
}

void syscall_buffer_cleanup(void) {
	if (syscall_buffer.records)
		kfree(syscall_buffer.records);
}



int syscall_buffer_write(const struct syscall_record* record)
{
	unsigned long flags;
	unsigned int next_head;

	if (!record)
		return -EINVAL;

	spin_lock_irqsave(&syscall_buffer.lock, flags);

	next_head = (syscall_buffer.head + 1) % SYSCALL_BUFFER_SIZE;

	/* If buffer is full, overwrite oldest entry */
	if (next_head == syscall_buffer.tail)
		syscall_buffer.tail = (syscall_buffer.tail + 1) % SYSCALL_BUFFER_SIZE;

	memcpy(&syscall_buffer.records[syscall_buffer.head], record, sizeof(struct syscall_record));
	syscall_buffer.head = next_head;

	spin_unlock_irqrestore(&syscall_buffer.lock, flags);

	return 0;
}

int syscall_buffer_read(struct syscall_record* record)
{
	unsigned long flags;
	int error = 0;

	if (!record)
		return -EINVAL;

	spin_lock_irqsave(&syscall_buffer.lock, flags);

	if (syscall_buffer.head == syscall_buffer.tail) {
		error = -EAGAIN;
		goto out;
	}

	memcpy(record, &syscall_buffer.records[syscall_buffer.tail], sizeof(struct syscall_record));
	syscall_buffer.tail = (syscall_buffer.tail + 1) % SYSCALL_BUFFER_SIZE;

out:
	spin_unlock_irqrestore(&syscall_buffer.lock, flags);
	return error;
}