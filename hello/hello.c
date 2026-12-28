// SPDX-License-Identifier: GPL-2.0
/*
 * Toolchain check module for step 2 of docs/development-steps.md.
 * It only logs a line on load and on unload.
 */
#include <linux/init.h>
#include <linux/module.h>

static int __init hello_init(void)
{
	pr_info("hello: loaded\n");
	return 0;
}

static void __exit hello_exit(void)
{
	pr_info("hello: unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Toolchain check module");
