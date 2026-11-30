/* SPDX-License-Identifier: LGPL-2.1 OR MIT */

#include "test.h"

/* Kernel headers too old to have them is a skip too */
#if defined(FUTEX2_SIZE_U32) && defined(__NR_futex_waitv)
#define HAVE_WAITV
#endif
#if defined(FUTEX2_SIZE_U32) && defined(__NR_futex_wait) && \
    defined(__NR_futex_wake) && defined(__NR_futex_requeue)
#define HAVE_WAIT_WAKE
#endif

#define U32 FUTEX2_SIZE_U32

static __attribute__((unused))
struct timespec deadline_ms(long ms)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	t.tv_sec += ms / 1000;
	t.tv_nsec += (ms % 1000) * 1000000;
	if (t.tv_nsec >= 1000000000) {
		t.tv_sec++;
		t.tv_nsec -= 1000000000;
	}

	return t;
}

static __attribute__((unused))
long elapsed_ms(const struct timespec *from, const struct timespec *to)
{
	return (to->tv_sec - from->tv_sec) * 1000 +
	       (to->tv_nsec - from->tv_nsec) / 1000000;
}

/* Reap the child, it exits 0 if it was happy */
static __attribute__((unused))
bool child_ok(pid_t pid)
{
	int status = -1;

	waitpid(pid, &status, 0);

	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

#ifdef HAVE_WAIT_WAKE
static void test_wait_wake(uint32_t *word)
{
	struct timespec before, after, deadline;
	long ret;
	pid_t pid;

	*word = 0;
	ret = futex_wait(word, 1, FUTEX_BITSET_MATCH_ANY, U32, NULL, CLOCK_MONOTONIC);
	if (ret == -1 && errno == ENOSYS) {
		SKIP("futex_wait()/futex_wake()/futex_requeue() not supported here (Linux 6.7+)");
		return;
	}
	CHECK(ret == -1 && errno == EAGAIN);

	/* Absolute timeout */
	clock_gettime(CLOCK_MONOTONIC, &before);
	deadline = deadline_ms(50);
	ret = futex_wait(word, 0, FUTEX_BITSET_MATCH_ANY, U32, &deadline, CLOCK_MONOTONIC);
	clock_gettime(CLOCK_MONOTONIC, &after);
	CHECK(ret == -1 && errno == ETIMEDOUT);
	CHECK(elapsed_ms(&before, &after) >= 45);
	CHECK(elapsed_ms(&before, &after) < 1000);

	CHECK(futex_wake(word, FUTEX_BITSET_MATCH_ANY, 1, U32) == 0);

	pid = fork();
	if (pid == 0) {
		deadline = deadline_ms(5000);
		while (__atomic_load_n(word, __ATOMIC_ACQUIRE) == 0) {
			if (futex_wait(word, 0, FUTEX_BITSET_MATCH_ANY, U32,
				       &deadline, CLOCK_MONOTONIC) == -1 &&
			    errno == ETIMEDOUT)
				_exit(2);
		}
		_exit(0);
	}

	CHECK(pid > 0);
	if (pid > 0) {
		for (int i = 0; i < 1000; i++) {
			ret = futex_wake(word, FUTEX_BITSET_MATCH_ANY, 1, U32);
			if (ret != 0)
				break;
			usleep(1000);
		}
		CHECK(ret == 1);

		__atomic_store_n(word, 1, __ATOMIC_RELEASE);
		futex_wake(word, FUTEX_BITSET_MATCH_ANY, 1, U32);
		CHECK(child_ok(pid));
	}
}

static void test_requeue(uint32_t *from, uint32_t *to)
{
	struct futex_waitv waiters[2] = {
		{ .uaddr = (uintptr_t) from, .val = 1, .flags = U32 },
		{ .uaddr = (uintptr_t) to, .flags = U32 },
	};
	struct timespec deadline;
	long ret;
	pid_t pid;

	*from = 0;
	*to = 0;

	/* from isn't 1 */
	ret = futex_requeue(waiters, 0, 0, 1);
	if (ret == -1 && errno == ENOSYS)
		return;
	CHECK(ret == -1 && errno == EAGAIN);

	/* Nobody to move */
	waiters[0].val = 0;
	CHECK(futex_requeue(waiters, 0, 0, 1) == 0);

	/* The child sleeps on from, gets requeued to to, so only a wake on to gets it */
	pid = fork();
	if (pid == 0) {
		deadline = deadline_ms(5000);
		while (__atomic_load_n(from, __ATOMIC_ACQUIRE) == 0) {
			if (futex_wait(from, 0, FUTEX_BITSET_MATCH_ANY, U32,
				       &deadline, CLOCK_MONOTONIC) == -1 &&
			    errno == ETIMEDOUT)
				_exit(2);
		}
		_exit(0);
	}

	CHECK(pid > 0);
	if (pid > 0) {
		/* Retry until the child is asleep and gets moved */
		for (int i = 0; i < 1000; i++) {
			ret = futex_requeue(waiters, 0, 0, 1);
			if (ret != 0)
				break;
			usleep(1000);
		}
		CHECK(ret == 1);

		__atomic_store_n(from, 1, __ATOMIC_RELEASE);
		CHECK(futex_wake(from, FUTEX_BITSET_MATCH_ANY, 1, U32) == 0);
		CHECK(futex_wake(to, FUTEX_BITSET_MATCH_ANY, 1, U32) == 1);
		CHECK(child_ok(pid));
	}
}

#endif /* HAVE_WAIT_WAKE */

#ifdef HAVE_WAITV
static void test_waitv(uint32_t *words)
{
	struct futex_waitv waiters[2] = {
		{ .uaddr = (uintptr_t) &words[0], .flags = U32 },
		{ .uaddr = (uintptr_t) &words[1], .flags = U32 },
	};
	struct timespec deadline;
	pid_t pid;
	long ret;

	words[0] = 0;
	words[1] = 0;

	/* EAGAIN if any word doesn't match */
	waiters[1].val = 1;
	ret = futex_waitv(waiters, 2, 0, NULL, CLOCK_MONOTONIC);
	if (ret == -1 && errno == ENOSYS) {
		SKIP("futex_waitv() not supported here (Linux 5.16+)");
		return;
	}
	CHECK(ret == -1 && errno == EAGAIN);
	waiters[1].val = 0;

	deadline = deadline_ms(50);
	ret = futex_waitv(waiters, 2, 0, &deadline, CLOCK_MONOTONIC);
	CHECK(ret == -1 && errno == ETIMEDOUT);

	/* Woken through the second one, the child checks waitv says so */
	pid = fork();
	if (pid == 0) {
		deadline = deadline_ms(5000);
		ret = futex_waitv(waiters, 2, 0, &deadline, CLOCK_MONOTONIC);
		_exit(ret == 1 ? 0 : 3);
	}

	CHECK(pid > 0);
	if (pid > 0) {
		/* Plain futex() wakes waitv waiters too */
		for (int i = 0; i < 1000; i++) {
			ret = futex(&words[1], FUTEX_WAKE, 1, NULL, NULL, 0);
			if (ret != 0)
				break;
			usleep(1000);
		}
		CHECK(ret == 1);
		CHECK(child_ok(pid));
	}
}

#endif /* HAVE_WAITV */

int main(void)
{
	uint32_t *words;

	words = mmap(NULL, 4 * sizeof(*words), PROT_READ | PROT_WRITE,
		     MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	CHECK(words != MAP_FAILED);
	if (words == MAP_FAILED)
		return test_done();

#ifdef HAVE_WAITV
	test_waitv(&words[0]);
#else
	SKIP("futex_waitv() not in the kernel headers");
#endif
#ifdef HAVE_WAIT_WAKE
	test_wait_wake(&words[2]);
	test_requeue(&words[2], &words[3]);
#else
	SKIP("futex_wait()/futex_wake()/futex_requeue() not in the kernel headers");
#endif

	return test_done();
}
