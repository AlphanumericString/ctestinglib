#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#define CTESTS_INTERNAL_TESTS
#include "ct_internal.h"

// Run f() with the real stderr redirected to a pipe, optionally while stderr
// is also captured by ct_capture. The bytes that reached the real stderr are
// copied to buf. Returns 0 on success, -1 on error or when the capture was not
// left empty (the assertion output must bypass it).
int ctit_assert_stderr(int (*f)(void), bool capture, char *buf, size_t size,
					   int *ret)
{
	int		   saved;
	int		   pf[2];
	t_capture *cap;
	size_t	   len;
	ssize_t	   n;
	bool	   ok;

	if (!f || !buf || size == 0)
		return (-1);
	saved = dup(STDERR_FILENO);
	if (saved == -1)
		return (-1);
	if (pipe(pf) == -1)
		return (close(saved), -1);
	if (dup2(pf[1], STDERR_FILENO) == -1)
		return (close(saved), close(pf[0]), close(pf[1]), -1);
	ok = true;
	cap = NULL;
	if (capture)
	{
		cap = ct_capture_create(STDERR_FILENO);
		if (!cap)
			ok = false;
	}
	if (ok)
	{
		if (ret)
			*ret = f();
		(void)fflush(stderr);
		if (cap && ct_capture_compare(cap, "") != 0)
			ok = false;
	}
	if (cap)
		ct_capture_destroy(cap);
	if (dup2(saved, STDERR_FILENO) == -1)
		ok = false;
	close(saved);
	close(pf[1]);
	len = 0;
	while (len < size - 1)
	{
		n = read(pf[0], buf + len, size - 1 - len);
		if (n < 0)
		{
			if (errno == EINTR)
				continue;
			ok = false;
			break;
		}
		if (n == 0)
			break;
		len += (size_t)n;
	}
	close(pf[0]);
	buf[len] = '\0';
	return (ok ? 0 : -1);
}
