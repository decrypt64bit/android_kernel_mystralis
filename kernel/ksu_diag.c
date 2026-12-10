// SPDX-License-Identifier: GPL-2.0
/*
 * Temporary diagnostic surface for KSUN manual-hook integration.
 *
 * Exposed on three read-only channels (whichever SELinux lets the shell
 * read): /proc/ksu_diag (relabeled), /proc/sys/kernel/ksu_diag and
 * /sys/kernel/ksu_diag. Counters are incremented at the manual-hook call
 * sites; globals are the driver's integration state. Remove once fixed.
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/namei.h>
#include <linux/proc_fs.h>
#include <linux/security.h>
#include <linux/seq_file.h>
#include <linux/sysctl.h>
#include <linux/sysfs.h>
#include <linux/uidgid.h>
#include <linux/xattr.h>

unsigned long ksu_diag_execveat_total;
unsigned long ksu_diag_execveat_init;
unsigned long ksu_diag_execveat_zygote;
unsigned long ksu_diag_faccessat_total;
unsigned long ksu_diag_stat_total;
unsigned long ksu_diag_read_total;
unsigned long ksu_diag_read_initcomm;
unsigned long ksu_diag_reboot_magicpair_total;

extern bool ksu_boot_completed;
extern bool ksu_ksud_present;
extern bool ksu_module_mounted;
extern uid_t ksu_manager_appid;
extern bool ksu_init_rc_hook;
extern bool ksu_execveat_hook;
extern bool ksu_vfs_read_hook;

static int ksu_diag_format(char *buf, size_t size)
{
	return snprintf(buf, size,
		"execveat_total=%lu\n"
		"execveat_init=%lu\n"
		"execveat_zygote=%lu\n"
		"faccessat_total=%lu\n"
		"stat_total=%lu\n"
		"read_total=%lu\n"
		"read_initcomm=%lu\n"
		"reboot_magicpair=%lu\n"
		"ksu_vfs_read_hook=%d\n"
		"ksu_init_rc_hook=%d\n"
		"ksu_execveat_hook=%d\n"
		"ksu_ksud_present=%d\n"
		"ksu_module_mounted=%d\n"
		"ksu_boot_completed=%d\n"
		"ksu_manager_appid=%u\n",
		ksu_diag_execveat_total,
		ksu_diag_execveat_init,
		ksu_diag_execveat_zygote,
		ksu_diag_faccessat_total,
		ksu_diag_stat_total,
		ksu_diag_read_total,
		ksu_diag_read_initcomm,
		ksu_diag_reboot_magicpair_total,
		ksu_vfs_read_hook ? 1 : 0,
		ksu_init_rc_hook ? 1 : 0,
		ksu_execveat_hook ? 1 : 0,
		ksu_ksud_present ? 1 : 0,
		ksu_module_mounted ? 1 : 0,
		ksu_boot_completed ? 1 : 0,
		(unsigned)ksu_manager_appid);
}

/* procfs channel */
static int ksu_diag_show(struct seq_file *m, void *v)
{
	char *buf = kmalloc(PAGE_SIZE, GFP_KERNEL);
	int len;

	if (!buf)
		return -ENOMEM;
	len = ksu_diag_format(buf, PAGE_SIZE);
	seq_puts(m, buf);
	kfree(buf);
	return len < 0 ? len : 0;
}

static int ksu_diag_open(struct inode *inode, struct file *file)
{
	return single_open(file, ksu_diag_show, NULL);
}

static const struct file_operations ksu_diag_fops = {
	.owner = THIS_MODULE,
	.open = ksu_diag_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

/* sysctl channel: refresh a string buffer, let proc_dostring serve it */
static char ksu_diag_str[1024];

static int ksu_diag_sysctl_handler(struct ctl_table *table, int write,
				   void __user *buffer, size_t *lenp,
				   loff_t *ppos)
{
	if (!write)
		ksu_diag_format(ksu_diag_str, sizeof(ksu_diag_str));
	return proc_dostring(table, write, buffer, lenp, ppos);
}

static struct ctl_table ksu_diag_sysctl_table[] = {
	{
		.procname = "ksu_diag",
		.data = ksu_diag_str,
		.maxlen = sizeof(ksu_diag_str),
		.mode = 0444,
		.proc_handler = ksu_diag_sysctl_handler,
	},
	{ }
};

static struct ctl_table ksu_diag_kernel_table[] = {
	{
		.procname = "kernel",
		.mode = 0555,
		.child = ksu_diag_sysctl_table,
	},
	{ }
};

/* sysfs channel */
static ssize_t ksu_diag_attr_show(struct kobject *kobj,
				  struct kobject_attribute *attr, char *buf)
{
	return ksu_diag_format(buf, PAGE_SIZE);
}

static struct kobject_attribute ksu_diag_attr =
	__ATTR(ksu_diag, 0444, ksu_diag_attr_show, NULL);

static int __init ksu_diag_init(void)
{
	struct path path;
	struct proc_dir_entry *pde;

	pde = proc_create("ksu_diag", 0444, NULL, &ksu_diag_fops);
	if (pde && !kern_path("/proc/ksu_diag", 0, &path)) {
		/*
		 * Shell cannot read unknown proc files (SELinux proc
		 * restrictions). Relabel to proc_cmdline, which the shell
		 * domain is allowed to read. Best effort.
		 */
		const char *label = "u:object_r:proc_cmdline:s0";

		vfs_setxattr(path.dentry->d_inode, XATTR_NAME_SELINUX,
			     label, strlen(label), 0);
		path_put(&path);
	}

	register_sysctl_table(ksu_diag_kernel_table);
	sysfs_create_file(kernel_kobj, &ksu_diag_attr.attr);
	return 0;
}
module_init(ksu_diag_init);
