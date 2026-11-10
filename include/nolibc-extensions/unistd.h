/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * unistd.h functions missing from NOLIBC
 */

#ifndef __NOLIBC_EXT_UNISTD_H
#define __NOLIBC_EXT_UNISTD_H

/* archs that don't have setgid32 never had 16 bit gids, same for uids */
#ifndef __NR_setgid32
#define __NR_setgid32 __NR_setgid
#endif

#ifndef __NR_setuid32
#define __NR_setuid32 __NR_setuid
#endif

static __attribute__((unused))
int _sys_setgid(gid_t gid)
{
	return __nolibc_syscall1(__NR_setgid32, gid);
}

static __attribute__((unused))
int setgid(gid_t gid)
{
	return __sysret(_sys_setgid(gid));
}

static __attribute__((unused))
int _sys_setuid(uid_t uid)
{
	return __nolibc_syscall1(__NR_setuid32, uid);
}

static __attribute__((unused))
int setuid(uid_t uid)
{
	return __sysret(_sys_setuid(uid));
}

/*
 * The generic syscall table has no plain rename, and renameat is only
 * there for the arches that ask for it, riscv and loongarch don't, so
 * fall back to renameat2 with no flags.
 */
static __attribute__((unused))
int _sys_rename(const char *old, const char *new)
{
#if defined(__NR_rename)
	return __nolibc_syscall2(__NR_rename, old, new);
#elif defined(__NR_renameat)
	return __nolibc_syscall4(__NR_renameat, AT_FDCWD, old, AT_FDCWD, new);
#else
	return __nolibc_syscall5(__NR_renameat2, AT_FDCWD, old, AT_FDCWD, new, 0);
#endif
}

static __attribute__((unused))
int rename(const char *old, const char *new)
{
	return __sysret(_sys_rename(old, new));
}

static __attribute__((unused))
int _sys_sync(void)
{
	return __nolibc_syscall0(__NR_sync);
}

static __attribute__((unused))
void sync(void)
{
	_sys_sync();
}

/*
 * The generic syscall table and arm EABI have no alarm, so there it is
 * built out of setitimer(). The time left on the old timer is rounded
 * the way the kernel's own alarm() does it: to the nearest second, but
 * never down to 0 while the timer is still running.
 */
#ifdef __NR_alarm
static __attribute__((unused))
unsigned int _sys_alarm(unsigned int seconds)
{
	return __nolibc_syscall1(__NR_alarm, seconds);
}

static __attribute__((unused))
unsigned int alarm(unsigned int seconds)
{
	return _sys_alarm(seconds);
}
#else
/* struct itimerval and ITIMER_REAL come in with the uapi via types.h */
static __attribute__((unused))
unsigned int alarm(unsigned int seconds)
{
	struct itimerval new = { .it_value = { .tv_sec = seconds } };
	struct itimerval old;

	if (__sysret(__nolibc_syscall3(__NR_setitimer, ITIMER_REAL,
				       &new, &old)) < 0)
		return 0;

	return old.it_value.tv_sec +
	       ((!old.it_value.tv_sec && old.it_value.tv_usec) ||
		old.it_value.tv_usec >= 500000);
}
#endif

static __attribute__((unused))
ssize_t _sys_readlinkat(int dir, const char *path, char *buf, size_t size)
{
	return __nolibc_syscall4(__NR_readlinkat, dir, path, buf, size);
}

static __attribute__((unused))
ssize_t readlinkat(int dir, const char *path, char *buf, size_t size)
{
	return __sysret(_sys_readlinkat(dir, path, buf, size));
}

static __attribute__((unused))
int _sys_unlinkat(int dir, const char *path, int flags)
{
	return __nolibc_syscall3(__NR_unlinkat, dir, path, flags);
}

static __attribute__((unused))
int unlinkat(int dir, const char *path, int flags)
{
	return __sysret(_sys_unlinkat(dir, path, flags));
}

static __attribute__((unused))
int _sys_sethostname(const char *name, size_t size)
{
	return __nolibc_syscall2(__NR_sethostname, name, size);
}

static __attribute__((unused))
int sethostname(const char *name, size_t size)
{
	return __sysret(_sys_sethostname(name, size));
}

#endif /* __NOLIBC_EXT_UNISTD_H */
