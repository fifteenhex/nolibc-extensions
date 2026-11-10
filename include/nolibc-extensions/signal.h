/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * sigaction() and the sigset_t helpers for NOLIBC
 */

#ifndef __NOLIBC_EXT_SIGNAL_H
#define __NOLIBC_EXT_SIGNAL_H

/*
 * The uapi headers disagree about how many signals there are: x86, arm,
 * m68k, alpha and s390 only have NSIG at the old 32, the generic ones
 * have _NSIG at 64 and mips has it at 128. Where it is missing the
 * kernel's is 64.
 */
#ifndef _NSIG
#define _NSIG 64
#endif

/* The size of the kernel's sigset_t, rt_sigaction() takes no other */
#define SIGSETSZ (_NSIG / 8)

#define __NOLIBC_EXT_STR(_s) #_s
#define NOLIBC_EXT_STR(_s) __NOLIBC_EXT_STR(_s)

/*
 * sparc's uapi has no userspace struct sigaction to convert from, so
 * there is no sigaction() there yet.
 */
#ifndef __sparc__

/*
 * The uapi struct sigaction is the shape libcs want, not the one
 * rt_sigaction() takes. The kernel's is handler, flags, restorer if the
 * arch has one, mask, except on mips where the flags come first. The
 * kernel decides about the restorer with __ARCH_HAS_SA_RESTORER, which
 * isn't uapi: it goes with SA_RESTORER, except that m68k has the field
 * without the flag.
 */
struct ksigaction {
#ifdef __mips__
	unsigned int flags;
	__sighandler_t handler;
#else
	__sighandler_t handler;
	unsigned long flags;
#endif
#if defined(SA_RESTORER) || defined(__m68k__)
	void (*restorer)(void);
#endif
	unsigned long mask[SIGSETSZ / sizeof(unsigned long)];
};

#if defined(SA_RESTORER) && defined(__x86_64__)
#define NOLIBC_EXT_HAS_RESTORER
/* x86-64 doesn't have trampolines in the kernel, so we must provide it here */
__asm__(
	".text\n"
	".weak __nolibc_ext_restorer\n"
	"__nolibc_ext_restorer:\n"
	"	movq $" NOLIBC_EXT_STR(__NR_rt_sigreturn) ", %rax\n"
	"	syscall\n"
);
void __nolibc_ext_restorer(void);
#endif

static __attribute__((unused))
int _sys_sigaction(int sig, const struct ksigaction *act,
		   struct ksigaction *oldact)
{
	return __nolibc_syscall4(__NR_rt_sigaction, sig, act, oldact, SIGSETSZ);
}

/* oldact isn't converted back yet, nothing here has wanted it */
static __attribute__((unused))
int sigaction(int sig, const struct sigaction *act, struct sigaction *oldact)
{
	struct ksigaction kact = { 0 };

	if (oldact)
		return __sysret(-EINVAL);

	if (!act)
		return __sysret(_sys_sigaction(sig, NULL, NULL));

	kact.handler = act->sa_handler;
	kact.flags = act->sa_flags;
	/* The uapi sa_mask is only a word on some 32 bit arches */
	memcpy(kact.mask, &act->sa_mask,
	       sizeof(act->sa_mask) < sizeof(kact.mask) ?
	       sizeof(act->sa_mask) : sizeof(kact.mask));
#ifdef NOLIBC_EXT_HAS_RESTORER
	kact.flags |= SA_RESTORER;
	kact.restorer = __nolibc_ext_restorer;
#endif

	return __sysret(_sys_sigaction(sig, &kact, NULL));
}

#endif /* __sparc__ */

#endif /* __NOLIBC_EXT_SIGNAL_H */
