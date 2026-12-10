/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Declarations for the KernelSU-Next manual hook entry points.
 *
 * On 4.9 the kprobe and syscall-table hook paths do not work, so the
 * driver runs in manual-hook mode (CONFIG_KSU_MANUAL_HOOK): the LSM
 * hooks register natively, and the syscall side is covered by explicit
 * call sites in fs/exec.c, fs/open.c, fs/stat.c, fs/read_write.c and
 * kernel/reboot.c (per the upstream non-GKI integration guide).
 * Prototypes mirror the driver headers and must stay in sync with them.
 */

#ifndef _LINUX_KSU_H
#define _LINUX_KSU_H

#include <linux/types.h>

#ifdef CONFIG_KSU_MANUAL_HOOK

struct filename;

/* feature/sucompat.h */
extern int ksu_handle_faccessat(int *dfd, const char __user **filename_user,
				int *mode, int *flags);
extern int ksu_handle_stat(int *dfd, const char __user **filename_user,
			   int *flags);

/* core/init.c: dispatches to both the sucompat and ksud execveat handlers */
extern int ksu_handle_execveat(int *fd, struct filename **filename_ptr,
			       void *argv, void *envp, int *flags);

/* supercall/supercall.c: how the manager obtains its anon inode fd */
extern int ksu_handle_sys_reboot(int magic1, int magic2, unsigned int cmd,
				 void __user **arg);

/* runtime/ksud_integration.c: init.rc proxy detection on read() */
extern int ksu_handle_sys_read(unsigned int fd);
extern bool ksu_vfs_read_hook __read_mostly;

#endif /* CONFIG_KSU_MANUAL_HOOK */

#endif /* _LINUX_KSU_H */
