/* SPDX-License-Identifier: LGPL-2.1 OR MIT */

#include "test.h"

static long elapsed_ms(const struct timespec *from, const struct timespec *to)
{
	return (to->tv_sec - from->tv_sec) * 1000 +
	       (to->tv_nsec - from->tv_nsec) / 1000000;
}

int main(void)
{
	const struct timespec timeout = { .tv_nsec = 50 * 1000000 };
	struct timespec before, after;
	int status = -1;
	uint32_t *word;
	pid_t pid;
	long ret;

	/* Shared so the child below waits on the same word */
	word = mmap(NULL, sizeof(*word), PROT_READ | PROT_WRITE,
		    MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	CHECK(word != MAP_FAILED);
	if (word == MAP_FAILED)
		return test_done();

	/* Word isn't 1, so EAGAIN without sleeping */
	*word = 0;
	ret = futex(word, FUTEX_WAIT, 1, NULL, NULL, 0);
	CHECK(ret == -1 && errno == EAGAIN);

	/* Nobody wakes this so it times out, breaks on 32 bit if the timespec is the wrong size */
	clock_gettime(CLOCK_MONOTONIC, &before);
	ret = futex(word, FUTEX_WAIT, 0, &timeout, NULL, 0);
	clock_gettime(CLOCK_MONOTONIC, &after);
	CHECK(ret == -1 && errno == ETIMEDOUT);
	CHECK(elapsed_ms(&before, &after) >= 45);
	CHECK(elapsed_ms(&before, &after) < 1000);

	/* Nobody waiting, nobody woken */
	CHECK(futex(word, FUTEX_WAKE, 1, NULL, NULL, 0) == 0);

	/*
	 * Wake the child with the word unchanged until that wakes someone,
	 * so we know it was asleep, then change the word and wake it for real.
	 */
	pid = fork();
	if (pid == 0) {
		const struct timespec giveup = { .tv_sec = 5 };

		while (__atomic_load_n(word, __ATOMIC_ACQUIRE) == 0) {
			if (futex(word, FUTEX_WAIT, 0, &giveup, NULL, 0) == -1 &&
			    errno == ETIMEDOUT)
				_exit(2);
		}
		_exit(*word == 42 ? 0 : 1);
	}

	CHECK(pid > 0);
	if (pid > 0) {
		for (int i = 0; i < 1000; i++) {
			ret = futex(word, FUTEX_WAKE, 1, NULL, NULL, 0);
			if (ret != 0)
				break;
			usleep(1000);
		}
		CHECK(ret == 1);

		__atomic_store_n(word, 42, __ATOMIC_RELEASE);
		futex(word, FUTEX_WAKE, 1, NULL, NULL, 0);
		waitpid(pid, &status, 0);
		CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}

	return test_done();
}
