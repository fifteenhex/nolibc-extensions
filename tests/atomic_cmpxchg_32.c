/* SPDX-License-Identifier: LGPL-2.1 OR MIT */

#include "test.h"

#define PROCS 4
#define LOOPS 1000

#ifdef __NR_atomic_cmpxchg_32
static void increment(uint32_t *counter)
{
	uint32_t old = __atomic_load_n(counter, __ATOMIC_SEQ_CST);
	uint32_t was;

	while ((was = atomic_cmpxchg_32(counter, old, old + 1)) != old)
		old = was;
}

#endif

int main(void)
{
#ifndef __NR_atomic_cmpxchg_32
	SKIP("atomic_cmpxchg_32() is m68k only");
#else
	int status, ok = 0;
	uint32_t *word;
	pid_t pids[PROCS];

	word = mmap(NULL, sizeof(*word), PROT_READ | PROT_WRITE,
		    MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	CHECK(word != MAP_FAILED);
	if (word == MAP_FAILED)
		return test_done();

	/* Page not touched yet, so the kernel has to fault it in first */
	CHECK(atomic_cmpxchg_32(word, 0, 5) == 0);
	CHECK(*word == 5);
	CHECK(atomic_cmpxchg_32(word, 4, 7) == 5);
	CHECK(*word == 5);
	CHECK(atomic_cmpxchg_32(word, 5, 7) == 5);
	CHECK(*word == 7);
	CHECK(atomic_cmpxchg_32(word, 7, 0xffffffff) == 7);
	CHECK(atomic_cmpxchg_32(word, 0xffffffff, 0) == 0xffffffff);
	CHECK(*word == 0);

	/*
	 * Lost updates show up as a short count. Only means something on real
	 * hardware: qemu-user's version isn't atomic between processes, so
	 * under qemu pin it (RUN="taskset -c 0 qemu-m68k") or it fails.
	 */
	for (int i = 0; i < PROCS; i++) {
		pids[i] = fork();
		if (pids[i] == 0) {
			for (int j = 0; j < LOOPS; j++)
				increment(word);
			_exit(0);
		}
	}
	for (int i = 0; i < PROCS; i++) {
		status = -1;
		if (pids[i] > 0)
			waitpid(pids[i], &status, 0);
		ok += WIFEXITED(status) && WEXITSTATUS(status) == 0;
	}
	CHECK(ok == PROCS);
	CHECK(*word == PROCS * LOOPS);
#endif

	return test_done();
}
