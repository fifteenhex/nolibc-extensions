/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * m68k's atomic_cmpxchg_32 for NOLIBC
 */

#ifndef __NOLIBC_EXT_ATOMIC_CMPXCHG_32_H
#define __NOLIBC_EXT_ATOMIC_CMPXCHG_32_H

#include <linux/unistd.h>

#ifdef __NR_atomic_cmpxchg_32
/*
 * uint32_t atomic_cmpxchg_32(uint32_t *mem, uint32_t oldval, uint32_t newval);
 *
 * If *mem is oldval set it to newval, returns what *mem was. For m68k
 * cpus without cas. The kernel wants newval, oldval and mem as the 6th
 * argument, and the result isn't an error so no __sysret. If *mem is
 * -516..-512 a signal can make the kernel take it for a restart code.
 */
static __attribute__((unused))
uint32_t atomic_cmpxchg_32(uint32_t *mem, uint32_t oldval, uint32_t newval)
{
	return __nolibc_syscall6(__NR_atomic_cmpxchg_32, newval, oldval, 0, 0, 0,
				 mem);
}
#endif /* __NR_atomic_cmpxchg_32 */

#endif /* __NOLIBC_EXT_ATOMIC_CMPXCHG_32_H */
