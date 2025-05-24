#ifndef _BLOCKLIST_H_
#define _BLOCKLIST_H_

#include <linux/types.h>

/* Add a path to the blocklist */
int blocklist_add(const char* path);

/* Remove a path from the blocklist */
int blocklist_remove(const char* path);

/* Check if a path is blocked */
bool is_path_blocked(const char* path);

#endif /* _BLOCKLIST_H_ */
