/* SPDX-License-Identifier: LGPL-2.1 OR MIT */

#include "test.h"

#define NOT_OURS (12345 | FUTEX_WAITERS)

/* The list entry sits next to its futex word, the offset is the same for all */
struct robust_word {
	struct robust_list node;
	uint32_t word;
};

struct shared {
	struct robust_word mine;
	struct robust_word other;
};

/* The child puts its TID in mine, other has someone else's */
static void child(struct shared *sh)
{
	static struct robust_list_head head;

	sh->other.word = NOT_OURS;

	head.list.next = &sh->mine.node;
	sh->mine.node.next = &sh->other.node;
	sh->other.node.next = &head.list;
	head.futex_offset = offsetof(struct robust_word, word);
	head.list_op_pending = NULL;

	if (set_robust_list(&head, sizeof(head)))
		_exit(2);

	__atomic_store_n(&sh->mine.word, gettid() | FUTEX_WAITERS,
			 __ATOMIC_SEQ_CST);

	/* Give the parent time to be asleep on it */
	usleep(200000);
	kill(getpid(), SIGKILL);
	_exit(4);
}

int main(void)
{
	struct robust_list_head head, *got;
	const struct timespec timeout = { .tv_sec = 5 };
	struct shared *sh;
	uint32_t val;
	size_t len;
	pid_t pid;
	long ret;

	ret = get_robust_list(0, &got, &len);
	if (ret == -1 && errno == ENOSYS) {
		SKIP("robust lists not supported here");
		return test_done();
	}
	CHECK(ret == 0);

	CHECK(set_robust_list(&head, sizeof(head) + 1) == -1 && errno == EINVAL);
	head.list.next = &head.list;
	head.futex_offset = 0;
	head.list_op_pending = NULL;
	CHECK(set_robust_list(&head, sizeof(head)) == 0);
	CHECK(get_robust_list(0, &got, &len) == 0);
	CHECK(got == &head && len == sizeof(head));

	sh = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS,
		  -1, 0);
	CHECK(sh != MAP_FAILED);
	if (sh == MAP_FAILED)
		return test_done();
	sh->mine.word = 0;
	sh->other.word = 0;

	pid = fork();
	if (pid == 0)
		child(sh);
	CHECK(pid > 0);
	if (pid < 0)
		return test_done();

	/* Wait for the child to own it, then sleep on it until it dies */
	for (int i = 0; i < 5000; i++) {
		val = __atomic_load_n(&sh->mine.word, __ATOMIC_SEQ_CST);
		if (val)
			break;
		usleep(1000);
	}
	CHECK((val & FUTEX_TID_MASK) == (uint32_t) pid);

	ret = futex(&sh->mine.word, FUTEX_WAIT, val, &timeout, NULL, 0);
	/* 0 means we really were woken, not timed out or too late */
	CHECK(ret == 0);

	val = __atomic_load_n(&sh->mine.word, __ATOMIC_SEQ_CST);
	CHECK(val == (FUTEX_WAITERS | FUTEX_OWNER_DIED));
	CHECK(sh->other.word == NOT_OURS);

	waitpid(pid, NULL, 0);

	return test_done();
}
