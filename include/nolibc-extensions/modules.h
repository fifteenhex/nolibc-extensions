/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * Kernel module loading and unloading for NOLIBC
 */

#ifndef __NOLIBC_EXT_MODULES_H
#define __NOLIBC_EXT_MODULES_H

static __attribute__((unused))
int _sys_finit_module(int fd, const char *params, int flags)
{
	return __nolibc_syscall3(__NR_finit_module, fd, params, flags);
}

static __attribute__((unused))
int finit_module(int fd, const char *params, int flags)
{
	return __sysret(_sys_finit_module(fd, params, flags));
}

#endif /* __NOLIBC_EXT_MODULES_H */
