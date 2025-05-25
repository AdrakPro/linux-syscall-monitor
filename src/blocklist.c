#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/slab.h>
#include "blocklist.h"

#define MAX_BLOCKLIST_SIZE 32

static char *blocklist[MAX_BLOCKLIST_SIZE];
static int blocklist_count = 0;

int blocklist_add(const char *path)
{
	if (blocklist_count >= MAX_BLOCKLIST_SIZE) {
		pr_warn("blocklist_add: blocklist is full, cannot add %s\n", path);
		return -1;
	}
	for (int i = 0; i < blocklist_count; i++) {
		if (strcmp(blocklist[i], path) == 0) {
			pr_info("blocklist_add: path already in blocklist: %s\n", path);
			return 0;
		}
	}
	blocklist[blocklist_count] = kstrdup(path, GFP_KERNEL);
	if (!blocklist[blocklist_count]) {
		pr_err("blocklist_add: failed to allocate memory for %s\n", path);
		return -ENOMEM;
	}

	blocklist_count++;
	pr_info("blocklist_add: added %s\n", path);
	return 0;
}

int blocklist_remove(const char *path)
{
	for (int i = 0; i < blocklist_count; i++) {
		if (strcmp(blocklist[i], path) == 0) {
			kfree(blocklist[i]);
			for (int j = i; j < blocklist_count - 1; j++) {
				blocklist[j] = blocklist[j + 1];
			}
			blocklist[blocklist_count - 1] = NULL;
			blocklist_count--;
			pr_info("blocklist_remove: removed %s\n", path);
			return 0;
		}
	}
	pr_info("blocklist_remove: path not found: %s\n", path);
	return -ENOENT;
}

bool is_path_blocked(const char *path)
{
	for (int i = 0; i < blocklist_count; i++) {
		if (strcmp(blocklist[i], path) == 0)
			return true;
	}
	return false;
}
