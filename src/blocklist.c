#include "blocklist.h"

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/spinlock.h>
#include <linux/types.h>

#define MAX_BLOCKLIST_ENTRIES 128
#define MAX_PATH_LEN 256
struct blocklist_entry {
    char path[MAX_PATH_LEN];
};

static struct blocklist_entry* entries[MAX_BLOCKLIST_ENTRIES];
static spinlock_t blocklist_lock;
static int find_index(const char* path) {
    int i;
    for (i = 0; i < MAX_BLOCKLIST_ENTRIES; ++i) {
        if (entries[i] && strcmp(entries[i]->path, path) == 0)
            return i;
    }
    return -1;
}

int blocklist_add(const char* path) {
    int i;
    struct blocklist_entry* new_entry;
    if (!path)
        return -EINVAL;
    // Allocate outside lock to avoid long lock time
    new_entry = kmalloc(sizeof(*new_entry), GFP_KERNEL);
    if (!new_entry)
        return -ENOMEM;
    strncpy(new_entry->path, path, MAX_PATH_LEN - 1);
    new_entry->path[MAX_PATH_LEN - 1] = '\0';
    spin_lock(&blocklist_lock);
    // Check for duplicates
    if (find_index(path) >= 0) {
        spin_unlock(&blocklist_lock);
        kfree(new_entry);
        return -EEXIST;
    }

    for (i = 0; i < MAX_BLOCKLIST_ENTRIES; ++i) {
        if (!entries[i]) {
            entries[i] = new_entry;
            spin_unlock(&blocklist_lock);
            return 0;
        }
    }
    spin_unlock(&blocklist_lock);
    kfree(new_entry);
    return -ENOSPC;
}

int blocklist_remove(const char* path) {
    int index;
    if (!path)
        return -EINVAL;
    spin_lock(&blocklist_lock);
    index = find_index(path);
    if (index < 0) {
        spin_unlock(&blocklist_lock);
        return -ENOENT;
    }
    kfree(entries[index]);
    entries[index] = NULL;
    spin_unlock(&blocklist_lock);
    return 0;
}

void blocklist_init(void) {
    spin_lock_init(&blocklist_lock);
    memset(entries, 0, sizeof(entries));
}
