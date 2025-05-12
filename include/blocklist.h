#ifndef _BLOCKLIST_H_
#define _BLOCKLIST_H_

/**
 * Adds a path to the blocklist.
 *
 * @param path The path of the executable to block.
 * @return 0 on success, or a negative error code on failure.
 */
int blocklist_add(const char* path);

/**
 * Removes a path from the blocklist.
 *
 * @param path The path of the executable to unblock.
 * @return 0 on success, or a negative error code on failure.
 */
int blocklist_remove(const char* path);

#endif
