#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "blocklist.h"

LIST_HEAD(blocklist_head);
DEFINE_SPINLOCK(blocklist_lock);

int blocklist_add(const char* path)
{
	struct blocklist_node* node;
	unsigned long flags;

	spin_lock_irqsave(&blocklist_lock, flags);
	list_for_each_entry(node, &blocklist_head, list)
	{
		if (strcmp(node->path, path) == 0) {
			spin_unlock_irqrestore(&blocklist_lock, flags);
			pr_info("blocklist_add: path already in blocklist: %s\n", path);
      
			return 0;
		}
	}
	spin_unlock_irqrestore(&blocklist_lock, flags);

	node = kmalloc(sizeof(struct blocklist_node), GFP_KERNEL);
  
	if (!node) {
		pr_err("blocklist_add: failed to allocate node for %s\n", path);
    
		return -ENOMEM;
	}

	node->path = kstrdup(path, GFP_KERNEL);
	if (!node->path) {
		kfree(node);
		pr_err("blocklist_add: failed to allocate path for %s\n", path);
    
		return -ENOMEM;
	}
  
	spin_lock_irqsave(&blocklist_lock, flags);
	list_add_tail(&node->list, &blocklist_head);
	spin_unlock_irqrestore(&blocklist_lock, flags);

	return 0;
}

int blocklist_remove(const char* path)
{
	struct blocklist_node *node, *tmp;
	unsigned long flags;
	int ret = -ENOENT;

	spin_lock_irqsave(&blocklist_lock, flags);
	list_for_each_entry_safe(node, tmp, &blocklist_head, list)
	{
		if (strcmp(node->path, path) == 0) {
			list_del(&node->list);
			kfree(node->path);
			kfree(node);
			ret = 0;
			break;
		}
	}
	spin_unlock_irqrestore(&blocklist_lock, flags);

	if (ret) 
    pr_info("blocklist_remove: path not found: %s\n", path);
  
	return ret;
}

bool is_exe_blocked(const char* path)
{
	struct blocklist_node* node;
	unsigned long flags;
	bool found = false;

	spin_lock_irqsave(&blocklist_lock, flags);
	list_for_each_entry(node, &blocklist_head, list)
	{
		if (strcmp(node->path, path) == 0) {
			found = true;
			break;
		}
	}
	spin_unlock_irqrestore(&blocklist_lock, flags);

	return found;
}
