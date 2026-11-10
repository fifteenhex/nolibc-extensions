/* SPDX-License-Identifier: LGPL-2.1 OR MIT */
/*
 * socket function definitions for NOLIBC
 *
 * Copyright (C) 2025 Daniel Palmer <daniel@thingy.jp>
 */

#ifndef _NOLIBC_SOCKET_H
#define _NOLIBC_SOCKET_H

/*
 * Taken out of a nolibc that carried it, so it sits here until nolibc
 * has sockets of its own. Everything it wants out of nolibc is already
 * in scope: nolibc.h is force included before any of this.
 */

#include <asm/socket.h>
#include <linux/in.h>
#include <linux/un.h>
#include <linux/uio.h>

#define AF_UNIX		1
#define AF_INET		2

/* Flags OR'd into socket()/accept4()'s type argument. On Linux these are
 * numerically the open() flags of the same meaning. */
#ifndef SOCK_NONBLOCK
#define SOCK_NONBLOCK O_NONBLOCK
#endif
#ifndef SOCK_CLOEXEC
#define SOCK_CLOEXEC O_CLOEXEC
#endif

/* send()/recv() flags */
#ifndef MSG_CTRUNC
#define MSG_CTRUNC 0x8
#endif
#ifndef MSG_TRUNC
#define MSG_TRUNC 0x20
#endif
#ifndef MSG_DONTWAIT
#define MSG_DONTWAIT 0x40
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0x4000
#endif
#ifndef MSG_CMSG_CLOEXEC
#define MSG_CMSG_CLOEXEC 0x40000000
#endif

/* Ancillary message types at SOL_SOCKET. Not in the uapi headers, the
 * kernel keeps these in its internal linux/socket.h. */
#ifndef SCM_RIGHTS
#define SCM_RIGHTS 0x01
#endif
#ifndef SCM_CREDENTIALS
#define SCM_CREDENTIALS 0x02
#endif

/* MIPS swaps the first two, see arch/mips/include/asm/socket.h */
enum sock_type {
#ifdef __mips__
	SOCK_DGRAM	= 1,
	SOCK_STREAM	= 2,
#else
	SOCK_STREAM	= 1,
	SOCK_DGRAM	= 2,
#endif
	SOCK_RAW	= 3,
	SOCK_RDM	= 4,
	SOCK_SEQPACKET	= 5,
	SOCK_DCCP	= 6,
	SOCK_PACKET	= 10,
};

struct sockaddr {
	uint16_t sa_family;
	char sa_data[14];
};

typedef uint32_t socklen_t;

/* These match the kernel's struct user_msghdr and struct cmsghdr: the
 * lengths are size_t there, not the int and socklen_t POSIX asks for. */
struct msghdr {
	void		*msg_name;
	socklen_t	msg_namelen;
	struct iovec	*msg_iov;
	size_t		msg_iovlen;
	void		*msg_control;
	size_t		msg_controllen;
	int		msg_flags;
};

struct cmsghdr {
	size_t	cmsg_len;
	int	cmsg_level;
	int	cmsg_type;
};

/* The kernel aligns control messages to a long */
#define CMSG_ALIGN(len)	(((len) + sizeof(long) - 1) & ~(sizeof(long) - 1))
#define CMSG_SPACE(len)	(CMSG_ALIGN(sizeof(struct cmsghdr)) + CMSG_ALIGN(len))
#define CMSG_LEN(len)	(CMSG_ALIGN(sizeof(struct cmsghdr)) + (len))
#define CMSG_DATA(cmsg)	((unsigned char *)(cmsg) + CMSG_ALIGN(sizeof(struct cmsghdr)))

/* The casts go through void * so that -Wcast-align=strict lets them
 * through, msg_control has to be suitably aligned by whoever set it. */
#define CMSG_FIRSTHDR(mhdr) \
	((mhdr)->msg_controllen >= sizeof(struct cmsghdr) ? \
	 (struct cmsghdr *)(void *)(mhdr)->msg_control : (struct cmsghdr *)NULL)

static __attribute__((unused))
struct cmsghdr *__cmsg_nxthdr(void *ctl, size_t size, struct cmsghdr *cmsg)
{
	unsigned char *end = (unsigned char *)ctl + size;
	unsigned char *next = (unsigned char *)cmsg + CMSG_ALIGN(cmsg->cmsg_len);

	if (cmsg->cmsg_len < sizeof(struct cmsghdr) ||
	    next + sizeof(struct cmsghdr) > end)
		return NULL;

	return (struct cmsghdr *)(void *)next;
}

#define CMSG_NXTHDR(mhdr, cmsg) \
	__cmsg_nxthdr((mhdr)->msg_control, (mhdr)->msg_controllen, (cmsg))

static __attribute__((unused))
uint16_t htons(uint16_t hostshort)
{
	return htobe16(hostshort);
}

static __attribute__((unused))
uint32_t htonl(uint32_t hostlong)
{
	return htobe32(hostlong);
}

static __attribute__((unused))
uint16_t ntohs(uint16_t netshort)
{
	return be16toh(netshort);
}

static __attribute__((unused))
uint32_t ntohl(uint32_t netlong)
{
	return be32toh(netlong);
}

static __attribute__((unused))
int _sys_socket(int domain, int type, int protocol)
{
	return __nolibc_syscall3(__NR_socket, domain, type, protocol);
}

static __attribute__((unused))
int socket(int domain, int type, int protocol)
{
	return __sysret(_sys_socket(domain, type, protocol));
}

static __attribute__((unused))
int _sys_socketpair(int domain, int type, int protocol, int sv[2])
{
	return __nolibc_syscall4(__NR_socketpair, domain, type, protocol, sv);
}

static __attribute__((unused))
int socketpair(int domain, int type, int protocol, int sv[2])
{
	return __sysret(_sys_socketpair(domain, type, protocol, sv));
}

static __attribute__((unused))
int _sys_bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
	return __nolibc_syscall3(__NR_bind, sockfd, addr, addrlen);
}

static __attribute__((unused))
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
	return __sysret(_sys_bind(sockfd, addr, addrlen));
}

static __attribute__((unused))
int _sys_listen(int sockfd, int backlog)
{
	return __nolibc_syscall2(__NR_listen, sockfd, backlog);
}

static __attribute__((unused))
int listen(int sockfd, int backlog)
{
	return __sysret(_sys_listen(sockfd, backlog));
}

/* i386 and m68k only have accept4() */
#ifdef __NR_accept
static __attribute__((unused))
int _sys_accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
	return __nolibc_syscall3(__NR_accept, sockfd, addr, addrlen);
}

static __attribute__((unused))
int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
	return __sysret(_sys_accept(sockfd, addr, addrlen));
}
#endif

static __attribute__((unused))
int _sys_accept4(int sockfd, struct sockaddr *addr, socklen_t *addrlen, int flags)
{
	return __nolibc_syscall4(__NR_accept4, sockfd, addr, addrlen, flags);
}

static __attribute__((unused))
int accept4(int sockfd, struct sockaddr *addr, socklen_t *addrlen, int flags)
{
	return __sysret(_sys_accept4(sockfd, addr, addrlen, flags));
}

static __attribute__((unused))
int _sys_connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
	return __nolibc_syscall3(__NR_connect, sockfd, addr, addrlen);
}

static __attribute__((unused))
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
	return __sysret(_sys_connect(sockfd, addr, addrlen));
}

static __attribute__((unused))
int _sys_setsockopt(int sockfd, int level, int optname,
		    const void *optval, socklen_t optlen)
{
	return __nolibc_syscall5(__NR_setsockopt, sockfd, level, optname, optval, optlen);
}

static __attribute__((unused))
int setsockopt(int sockfd, int level, int optname,
	       const void *optval, socklen_t optlen)
{
	return __sysret(_sys_setsockopt(sockfd, level, optname, optval, optlen));
}

static __attribute__((unused))
ssize_t _sys_sendto(int sockfd, const void *buf, size_t len, int flags,
		    const struct sockaddr *dest_addr, socklen_t addrlen)
{
	return __nolibc_syscall6(__NR_sendto, sockfd, buf, len, flags, dest_addr, addrlen);
}

static __attribute__((unused))
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
	       const struct sockaddr *dest_addr, socklen_t addrlen)
{
	return __sysret(_sys_sendto(sockfd, buf, len, flags, dest_addr, addrlen));
}

static __attribute__((unused))
ssize_t send(int sockfd, const void *buf, size_t len, int flags)
{
	return sendto(sockfd, buf, len, flags, NULL, 0);
}

static __attribute__((unused))
ssize_t _sys_recvfrom(int sockfd, void *buf, size_t len, int flags,
		      struct sockaddr *src_addr, socklen_t *addrlen)
{
	return __nolibc_syscall6(__NR_recvfrom, sockfd, buf, len, flags, src_addr, addrlen);
}

static __attribute__((unused))
ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
		 struct sockaddr *src_addr, socklen_t *addrlen)
{
	return __sysret(_sys_recvfrom(sockfd, buf, len, flags, src_addr, addrlen));
}

static __attribute__((unused))
ssize_t recv(int sockfd, void *buf, size_t len, int flags)
{
	return recvfrom(sockfd, buf, len, flags, NULL, NULL);
}

static __attribute__((unused))
ssize_t _sys_sendmsg(int sockfd, const struct msghdr *msg, int flags)
{
	return __nolibc_syscall3(__NR_sendmsg, sockfd, msg, flags);
}

static __attribute__((unused))
ssize_t sendmsg(int sockfd, const struct msghdr *msg, int flags)
{
	return __sysret(_sys_sendmsg(sockfd, msg, flags));
}

static __attribute__((unused))
ssize_t _sys_recvmsg(int sockfd, struct msghdr *msg, int flags)
{
	return __nolibc_syscall3(__NR_recvmsg, sockfd, msg, flags);
}

static __attribute__((unused))
ssize_t recvmsg(int sockfd, struct msghdr *msg, int flags)
{
	return __sysret(_sys_recvmsg(sockfd, msg, flags));
}

#endif /* _NOLIBC_SOCKET_H */
