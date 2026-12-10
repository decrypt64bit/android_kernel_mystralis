// SPDX-License-Identifier: GPL-2.0-only
/*
 * Embedded ksud binary (arm64, from KernelSU-Next manager v3.4.2),
 * provisioned to /data/adb/ksud from kernel context at first zygote
 * exec: manual-hook legacy installs have no other writer for it, and
 * a stale/corrupt on-device binary silently breaks ksud launch.
 * The .bin is copied into the objtree by kernel/Makefile (KSU_KSUD_BIN).
 */
#ifndef KSU_KSUD_BIN
#define KSU_KSUD_BIN "kernel/ksud.bin"
#endif
	.section .rodata, "a"
	.balign 16
	.global ksu_ksud_start
ksu_ksud_start:
	.incbin KSU_KSUD_BIN
	.global ksu_ksud_end
ksu_ksud_end:
