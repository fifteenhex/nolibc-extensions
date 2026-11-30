/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/* Minimal test harness, each test is a program that exits 0 on success */

#ifndef _NOLIBC_EXT_TEST_H
#define _NOLIBC_EXT_TEST_H

static int test_fails;

#define CHECK(_cond)								\
	do {									\
		if (_cond) {							\
			printf("ok   %s\n", #_cond);				\
		} else {							\
			printf("FAIL %s:%d: %s (errno %d)\n",			\
			       __FILE__, __LINE__, #_cond, errno);		\
			test_fails++;						\
		}								\
	} while (0)

/* For syscalls the kernel (or qemu-user) doesn't have */
#define SKIP(_what)	printf("skip %s\n", _what)

static inline int test_done(void)
{
	printf("%s\n", test_fails ? "FAILED" : "PASSED");

	return test_fails ? 1 : 0;
}

#endif /* _NOLIBC_EXT_TEST_H */
