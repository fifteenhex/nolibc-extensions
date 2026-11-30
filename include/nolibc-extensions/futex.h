/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * futex for NOLIBC
 */

#ifndef __NOLIBC_EXT_FUTEX_H
#define __NOLIBC_EXT_FUTEX_H

#include <linux/futex.h>
#include <linux/unistd.h>

/*
 * long futex(uint32_t *uaddr, int futex_op, uint32_t val,
 *            const struct timespec *timeout, uint32_t *uaddr2, uint32_t val3);
 *
 * Some ops take a uint32_t val2 in place of timeout, cast it.
 */

static __attribute__((unused))
long _sys_futex(uint32_t *uaddr, int futex_op, uint32_t val,
		const struct timespec *timeout, uint32_t *uaddr2, uint32_t val3)
{
	__nolibc_static_assert(sizeof(*timeout) == sizeof(struct __kernel_timespec));

#ifdef __NR_futex_time64
	/* time_t is 64 bit, the plain futex takes a 32 bit one on 32 bit arches */
	return __nolibc_syscall6(__NR_futex_time64, uaddr, futex_op, val,
				 timeout, uaddr2, val3);
#else
	return __nolibc_syscall6(__NR_futex, uaddr, futex_op, val,
				 timeout, uaddr2, val3);
#endif
}

static __attribute__((unused))
long futex(uint32_t *uaddr, int futex_op, uint32_t val,
	   const struct timespec *timeout, uint32_t *uaddr2, uint32_t val3)
{
	return __sysret(_sys_futex(uaddr, futex_op, val, timeout, uaddr2, val3));
}

#endif /* __NOLIBC_EXT_FUTEX_H */
