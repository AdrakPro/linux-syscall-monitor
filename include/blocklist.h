#ifndef _BLOCKLIST_H
#define _BLOCKLIST_H

#include <linux/list.h>
#include <linux/spinlock.h>

struct blocklist_node {
	char* path;
	struct list_head list;
};

extern struct list_head blocklist_head;
extern spinlock_t blocklist_lock;

bool is_exe_blocked(const char* path);
int blocklist_add(const char* path);
int blocklist_remove(const char* path);

#endif /* _BLOCKLIST_H */
