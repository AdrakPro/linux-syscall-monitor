#ifndef __BLOCKLIST_H__
#define __BLOCKLIST_H__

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

#endif /* __BLOCKLIST_H__ */
