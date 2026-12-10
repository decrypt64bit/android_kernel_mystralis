// SPDX-License-Identifier: GPL-2.0
/*
 * Temporary diagnostic surface: /proc/ksu_diag (read-only, world-readable).
 *
 * Counters incremented at the KSUN manual-hook call sites plus the driver
 * globals that decide integration, so a single boot log tells which link
 * in the chain (execveat -> ksud launch -> boot_completed -> manager
 * crowning -> fd install) is broken. Remove once integrated.
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uidgid.h>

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

static int ksu_diag_show(struct seq_file *m, void *v)
{
	seq_printf(m, "execveat_total=%lu\n", ksu_diag_execveat_total);
	seq_printf(m, "execveat_init=%lu\n", ksu_diag_execveat_init);
	seq_printf(m, "execveat_zygote=%lu\n", ksu_diag_execveat_zygote);
	seq_printf(m, "faccessat_total=%lu\n", ksu_diag_faccessat_total);
	seq_printf(m, "stat_total=%lu\n", ksu_diag_stat_total);
	seq_printf(m, "read_total=%lu\n", ksu_diag_read_total);
	seq_printf(m, "read_initcomm=%lu\n", ksu_diag_read_initcomm);
	seq_printf(m, "reboot_magicpair=%lu\n",
		   ksu_diag_reboot_magicpair_total);
	seq_printf(m, "ksu_vfs_read_hook=%d\n", ksu_vfs_read_hook ? 1 : 0);
	seq_printf(m, "ksu_init_rc_hook=%d\n", ksu_init_rc_hook ? 1 : 0);
	seq_printf(m, "ksu_execveat_hook=%d\n", ksu_execveat_hook ? 1 : 0);
	seq_printf(m, "ksu_ksud_present=%d\n", ksu_ksud_present ? 1 : 0);
	seq_printf(m, "ksu_module_mounted=%d\n",
		   ksu_module_mounted ? 1 : 0);
	seq_printf(m, "ksu_boot_completed=%d\n",
		   ksu_boot_completed ? 1 : 0);
	seq_printf(m, "ksu_manager_appid=%u\n", (unsigned)ksu_manager_appid);
	return 0;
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

static int __init ksu_diag_init(void)
{
	proc_create("ksu_diag", 0444, NULL, &ksu_diag_fops);
	return 0;
}
module_init(ksu_diag_init);
