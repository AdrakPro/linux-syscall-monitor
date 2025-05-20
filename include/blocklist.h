#ifndef _BLOCKLIST_H_
#define _BLOCKLIST_H_

#include <linux/types.h>  // for bool

/**
 * Adds a path to the blocklist.
 *
 * @param path The raw path of the executable to block (not normalized).
 * @return 0 on success, or a negative error code on failure.
 */
int blocklist_add(const char* path);

/**
 * Removes a path from the blocklist.
 *
 * @param path The raw path of the executable to unblock.
 * @return 0 on success, or a negative error code on failure.
 */
int blocklist_remove(const char* path);

/**
 * Initializes the blocklist module.
 */
void blocklist_init(void);

#endif /* _BLOCKLIST_H_ */
