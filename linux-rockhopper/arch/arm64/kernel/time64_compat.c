/*
 * Newer system calls for 32-bit (arm) programs: statx and the 64-bit time calls of Linux 5.1.
 * webOS 26's C library is built for kernel 5.4 and calls them without a fallback.
 *
 * The 32-bit ABI's 64-bit timespec has the layout of the native arm64 one, except that the upper half of tv_nsec is
 * padding which may hold garbage. So: clean it (on the caller's stack, compat_alloc_user_space) and call the native
 * function, or convert to the old 32-bit timespec where pointers or signal sets need the compat version.
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public
 * License version 2 as published by the Free Software Foundation.
 */
#include <linux/compat.h>
#include <linux/fcntl.h>
#include <linux/fs.h>
#include <linux/futex.h>
#include <linux/kdev_t.h>
#include <linux/socket.h>
#include <linux/stat.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

struct ts64 { s64 sec; u32 nsec; u32 pad; };

/* n clean native timespecs on the user stack; NULL stays NULL */
static struct timespec __user *clean(const void __user *p, int n, int *err)
{
	struct ts64 t[2];
	struct timespec k[2], __user *u;
	int i;

	*err = 0;
	if (!p)
		return NULL;
	u = compat_alloc_user_space(n * sizeof(*u));
	if (copy_from_user(t, p, n * sizeof(t[0])))
		goto fault;
	for (i = 0; i < n; i++) {
		k[i].tv_sec = t[i].sec;
		k[i].tv_nsec = t[i].nsec;	/* negative values become too large and are refused */
	}
	if (!copy_to_user(u, k, n * sizeof(k[0])))
		return u;
fault:
	*err = -EFAULT;
	return NULL;
}

/* the same as an old 32-bit timespec */
static struct compat_timespec __user *narrow(const void __user *p, int *err)
{
	struct ts64 t;
	struct compat_timespec k, __user *u;

	*err = 0;
	if (!p)
		return NULL;
	u = compat_alloc_user_space(sizeof(*u));
	if (copy_from_user(&t, p, sizeof(t)))
		goto fault;
	k.tv_sec = t.sec > INT_MAX ? INT_MAX : t.sec < 0 ? -1 : t.sec;
	k.tv_nsec = t.nsec;
	if (!copy_to_user(u, &k, sizeof(k)))
		return u;
fault:
	*err = -EFAULT;
	return NULL;
}

/* give the remaining time back (failure is ignored, as for read-only timeouts in fs/compat.c) */
static void widen(void __user *p, const struct compat_timespec __user *u)
{
	struct compat_timespec k;
	struct ts64 t = { 0 };

	if (!p || copy_from_user(&k, u, sizeof(k)))
		return;
	t.sec = k.tv_sec;
	t.nsec = k.tv_nsec;
	if (copy_to_user(p, &t, sizeof(t)))
		return;
}

COMPAT_SYSCALL_DEFINE2(clock_settime64, clockid_t, id, const void __user *, tp)
{
	int e;
	struct timespec __user *t = clean(tp, 1, &e);

	return e ? e : sys_clock_settime(id, t);
}

COMPAT_SYSCALL_DEFINE4(clock_nanosleep_time64, clockid_t, id, int, flags,
		       const void __user *, req, struct timespec __user *, rem)
{
	int e;
	struct timespec __user *t = clean(req, 1, &e);

	return e ? e : sys_clock_nanosleep(id, flags, t, rem);
}

COMPAT_SYSCALL_DEFINE4(timer_settime64, timer_t, id, int, flags,
		       const void __user *, new, struct itimerspec __user *, old)
{
	int e;
	struct timespec __user *t = clean(new, 2, &e);

	return e ? e : sys_timer_settime(id, flags, (struct itimerspec __user *)t, old);
}

COMPAT_SYSCALL_DEFINE4(timerfd_settime64, int, fd, int, flags,
		       const void __user *, new, struct itimerspec __user *, old)
{
	int e;
	struct timespec __user *t = clean(new, 2, &e);

	return e ? e : sys_timerfd_settime(fd, flags, (struct itimerspec __user *)t, old);
}

COMPAT_SYSCALL_DEFINE4(utimensat_time64, int, dfd, const char __user *, name,
		       const void __user *, times, int, flags)
{
	int e;
	struct timespec __user *t = clean(times, 2, &e);

	return e ? e : sys_utimensat(dfd, name, t, flags);
}

COMPAT_SYSCALL_DEFINE5(mq_timedsend_time64, mqd_t, q, const char __user *, msg,
		       compat_size_t, len, unsigned int, prio, const void __user *, to)
{
	int e;
	struct timespec __user *t = clean(to, 1, &e);

	return e ? e : sys_mq_timedsend(q, msg, len, prio, t);
}

COMPAT_SYSCALL_DEFINE5(mq_timedreceive_time64, mqd_t, q, char __user *, msg,
		       compat_size_t, len, unsigned int __user *, prio, const void __user *, to)
{
	int e;
	struct timespec __user *t = clean(to, 1, &e);

	return e ? e : sys_mq_timedreceive(q, msg, len, prio, t);
}

COMPAT_SYSCALL_DEFINE4(semtimedop_time64, int, id, struct sembuf __user *, ops,
		       unsigned int, n, const void __user *, to)
{
	int e;
	struct timespec __user *t = clean(to, 1, &e);

	return e ? e : sys_semtimedop(id, ops, n, t);
}

COMPAT_SYSCALL_DEFINE6(futex_time64, u32 __user *, addr, int, op, u32, val,
		       void __user *, to, u32 __user *, addr2, u32, val3)
{
	int e = 0, cmd = op & FUTEX_CMD_MASK;
	struct timespec __user *t = to;	/* a plain number for the other commands */

	if (cmd == FUTEX_WAIT || cmd == FUTEX_LOCK_PI || cmd == FUTEX_WAIT_BITSET || cmd == FUTEX_WAIT_REQUEUE_PI)
		t = clean(to, 1, &e);
	return e ? e : sys_futex(addr, op, val, t, addr2, val3);
}

COMPAT_SYSCALL_DEFINE6(pselect6_time64, int, n, compat_ulong_t __user *, in,
		       compat_ulong_t __user *, out, compat_ulong_t __user *, ex,
		       void __user *, to, void __user *, sig)
{
	int e;
	long r;
	struct compat_timespec __user *t = narrow(to, &e);

	if (e)
		return e;
	r = compat_sys_pselect6(n, in, out, ex, t, sig);
	widen(to, t);
	return r;
}

COMPAT_SYSCALL_DEFINE5(ppoll_time64, struct pollfd __user *, fds, unsigned int, n,
		       void __user *, to, const compat_sigset_t __user *, mask, compat_size_t, size)
{
	int e;
	long r;
	struct compat_timespec __user *t = narrow(to, &e);

	if (e)
		return e;
	r = compat_sys_ppoll(fds, n, t, mask, size);
	widen(to, t);
	return r;
}

COMPAT_SYSCALL_DEFINE5(recvmmsg_time64, int, fd, struct compat_mmsghdr __user *, msgs,
		       unsigned int, n, unsigned int, flags, void __user *, to)
{
	int e;
	long r;
	struct compat_timespec __user *t = narrow(to, &e);

	if (e)
		return e;
	r = compat_sys_recvmmsg(fd, msgs, n, flags, t);
	widen(to, t);
	return r;
}

COMPAT_SYSCALL_DEFINE4(rt_sigtimedwait_time64, compat_sigset_t __user *, set,
		       struct compat_siginfo __user *, info, const void __user *, to, compat_size_t, size)
{
	int e;
	struct compat_timespec __user *t = narrow(to, &e);

	return e ? e : compat_sys_rt_sigtimedwait(set, info, t, size);
}

struct statx_ts { s64 sec; u32 nsec; s32 pad; };
struct statx32 {	/* struct statx, the same on every architecture */
	u32 mask, blksize;
	u64 attributes;
	u32 nlink, uid, gid;
	u16 mode, pad0;
	u64 ino, size, blocks, attributes_mask;
	struct statx_ts atime, btime, ctime, mtime;
	u32 rdev_major, rdev_minor, dev_major, dev_minor;
	u64 spare[14];
};

COMPAT_SYSCALL_DEFINE5(statx, int, dfd, const char __user *, name, unsigned int, flags,
		       unsigned int, mask, struct statx32 __user *, out)
{
	struct kstat s;
	struct statx32 x;
	int e;

	BUILD_BUG_ON(sizeof(x) != 256);
	if ((mask & 0x80000000U) || (flags & 0x6000) == 0x6000)
		return -EINVAL;
	e = vfs_fstatat(dfd, name, &s, flags & ~0x6000);	/* AT_STATX_*: sync hints */
	if (e)
		return e;
	memset(&x, 0, sizeof(x));
	x.mask = 0x7ff;	/* STATX_BASIC_STATS: all but the creation time */
	x.blksize = s.blksize;
	x.nlink = s.nlink;
	x.uid = from_kuid_munged(current_user_ns(), s.uid);
	x.gid = from_kgid_munged(current_user_ns(), s.gid);
	x.mode = s.mode;
	x.ino = s.ino;
	x.size = s.size;
	x.blocks = s.blocks;
	x.atime.sec = s.atime.tv_sec;
	x.atime.nsec = s.atime.tv_nsec;
	x.mtime.sec = s.mtime.tv_sec;
	x.mtime.nsec = s.mtime.tv_nsec;
	x.ctime.sec = s.ctime.tv_sec;
	x.ctime.nsec = s.ctime.tv_nsec;
	x.rdev_major = MAJOR(s.rdev);
	x.rdev_minor = MINOR(s.rdev);
	x.dev_major = MAJOR(s.dev);
	x.dev_minor = MINOR(s.dev);
	return copy_to_user(out, &x, sizeof(x)) ? -EFAULT : 0;
}
