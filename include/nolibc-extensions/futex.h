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

/*
 * long set_robust_list(struct robust_list_head *head, size_t len);
 * long get_robust_list(int pid, struct robust_list_head **head, size_t *len);
 *
 * When a thread exits the kernel walks its robust list, and any futex
 * word on it still holding the thread's TID gets FUTEX_OWNER_DIED set
 * and, if FUTEX_WAITERS is set, a waiter woken.
 */

static __attribute__((unused))
long _sys_set_robust_list(struct robust_list_head *head, size_t len)
{
	return __nolibc_syscall2(__NR_set_robust_list, head, len);
}

static __attribute__((unused))
long set_robust_list(struct robust_list_head *head, size_t len)
{
	return __sysret(_sys_set_robust_list(head, len));
}

static __attribute__((unused))
long _sys_get_robust_list(int pid, struct robust_list_head **head, size_t *len)
{
	return __nolibc_syscall3(__NR_get_robust_list, pid, head, len);
}

static __attribute__((unused))
long get_robust_list(int pid, struct robust_list_head **head, size_t *len)
{
	return __sysret(_sys_get_robust_list(pid, head, len));
}

/*
 * futex2: futex_waitv() is Linux 5.16, the rest 6.7, older kernels give
 * ENOSYS. They take FUTEX2_* flags, FUTEX2_SIZE_U32 is required. Timeouts
 * are absolute on clockid and always 64 bit, so no _time64.
 */

#ifdef __NR_futex_waitv
/*
 * long futex_waitv(struct futex_waitv *waiters, unsigned int nr_futexes,
 *                  unsigned int flags, const struct timespec *timeout,
 *                  clockid_t clockid);
 *
 * Wait on up to FUTEX_WAITV_MAX futexes, returns the index of the one
 * that woke us. flags must be 0.
 */

static __attribute__((unused))
long _sys_futex_waitv(struct futex_waitv *waiters, unsigned int nr_futexes,
		      unsigned int flags, const struct timespec *timeout,
		      clockid_t clockid)
{
	__nolibc_static_assert(sizeof(*timeout) == sizeof(struct __kernel_timespec));

	return __nolibc_syscall5(__NR_futex_waitv, waiters, nr_futexes, flags,
				 timeout, clockid);
}

static __attribute__((unused))
long futex_waitv(struct futex_waitv *waiters, unsigned int nr_futexes,
		 unsigned int flags, const struct timespec *timeout,
		 clockid_t clockid)
{
	return __sysret(_sys_futex_waitv(waiters, nr_futexes, flags, timeout,
					 clockid));
}
#endif /* __NR_futex_waitv */

#ifdef __NR_futex_wake
/*
 * long futex_wake(void *uaddr, unsigned long mask, int nr, unsigned int flags);
 *
 * Wakes up to nr waiters whose mask overlaps mask, returns how many.
 */

static __attribute__((unused))
long _sys_futex_wake(void *uaddr, unsigned long mask, int nr, unsigned int flags)
{
	return __nolibc_syscall4(__NR_futex_wake, uaddr, mask, nr, flags);
}

static __attribute__((unused))
long futex_wake(void *uaddr, unsigned long mask, int nr, unsigned int flags)
{
	return __sysret(_sys_futex_wake(uaddr, mask, nr, flags));
}
#endif /* __NR_futex_wake */

#ifdef __NR_futex_wait
/*
 * long futex_wait(void *uaddr, unsigned long val, unsigned long mask,
 *                 unsigned int flags, const struct timespec *timeout,
 *                 clockid_t clockid);
 *
 * Sleeps while *uaddr == val until woken or timeout (NULL for none).
 */

static __attribute__((unused))
long _sys_futex_wait(void *uaddr, unsigned long val, unsigned long mask,
		     unsigned int flags, const struct timespec *timeout,
		     clockid_t clockid)
{
	__nolibc_static_assert(sizeof(*timeout) == sizeof(struct __kernel_timespec));

	return __nolibc_syscall6(__NR_futex_wait, uaddr, val, mask, flags,
				 timeout, clockid);
}

static __attribute__((unused))
long futex_wait(void *uaddr, unsigned long val, unsigned long mask,
		unsigned int flags, const struct timespec *timeout,
		clockid_t clockid)
{
	return __sysret(_sys_futex_wait(uaddr, val, mask, flags, timeout,
					clockid));
}
#endif /* __NR_futex_wait */

#ifdef __NR_futex_requeue
/*
 * long futex_requeue(struct futex_waitv *waiters, unsigned int flags,
 *                    int nr_wake, int nr_requeue);
 *
 * Moves waiters from waiters[0] to waiters[1]: wakes nr_wake, requeues
 * up to nr_requeue of the rest, returns the total. EAGAIN if waiters[0]'s
 * word isn't its val. Both need the same flags, flags must be 0.
 */

static __attribute__((unused))
long _sys_futex_requeue(struct futex_waitv *waiters, unsigned int flags,
			int nr_wake, int nr_requeue)
{
	return __nolibc_syscall4(__NR_futex_requeue, waiters, flags, nr_wake,
				 nr_requeue);
}

static __attribute__((unused))
long futex_requeue(struct futex_waitv *waiters, unsigned int flags,
		   int nr_wake, int nr_requeue)
{
	return __sysret(_sys_futex_requeue(waiters, flags, nr_wake, nr_requeue));
}
#endif /* __NR_futex_requeue */

#endif /* __NOLIBC_EXT_FUTEX_H */
