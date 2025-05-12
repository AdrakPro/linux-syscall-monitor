#include "blocklist.h"

#include <linux/kernel.h>

int blocklist_add(const char* path) {
    pr_info("blocklist_add: %s\n", path);
    return 0;
}

int blocklist_remove(const char* path) {
    pr_info("blocklist_remove: %s\n", path);
    return 0;
}
