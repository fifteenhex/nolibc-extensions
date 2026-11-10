/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * Extended attributes for NOLIBC
 */

#ifndef __NOLIBC_EXT_XATTR_H
#define __NOLIBC_EXT_XATTR_H

static __attribute__((unused))
int _sys_setxattr(const char *path, const char *name,
		 const void *value, size_t size, int flags)
{
	return __nolibc_syscall5(__NR_setxattr, path, name, value, size, flags);
}

static __attribute__((unused))
int setxattr(const char *path, const char *name,
	     const void *value, size_t size, int flags)
{
	return __sysret(_sys_setxattr(path, name, value, size, flags));
}

static __attribute__((unused))
ssize_t _sys_getxattr(const char *path, const char *name,
		     void *value, size_t size)
{
	return __nolibc_syscall4(__NR_getxattr, path, name, value, size);
}

static __attribute__((unused))
ssize_t getxattr(const char *path, const char *name,
		 void *value, size_t size)
{
	return __sysret(_sys_getxattr(path, name, value, size));
}

#endif /* __NOLIBC_EXT_XATTR_H */
