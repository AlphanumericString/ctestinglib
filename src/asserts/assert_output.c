#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

#define CTESTS_INTERNAL
#include "ct_internal.h"

// A duplicate of the real stderr, taken before ct_capture redirects fd 2. It
// is only used while stderr is captured, so assertion diagnostics bypass the
// capture instead of being swallowed by it. A raw descriptor is used instead
// of a FILE* so that forked tests can not flush a buffer twice.
static int			g_diag_fd = -1;
static bool			g_diag_ready = false;
static unsigned int g_stderr_capture_depth = 0;

static void cti_diag_close(void)
{
	if (g_diag_fd != -1)
		close(g_diag_fd);
	g_diag_fd = -1;
	g_diag_ready = false;
}

void cti_diag_init(void)
{
	// A previous capture may have failed after saving stderr, or stderr may
	// have been redirected by the caller since then: when no stderr capture is
	// active, save the current descriptor again.
	if (g_diag_ready && g_stderr_capture_depth == 0)
		cti_diag_close();
	if (g_diag_ready)
		return;
	g_diag_ready = true;
	g_diag_fd = dup(STDERR_FILENO);
	if (g_diag_fd != -1)
		(void)fcntl(g_diag_fd, F_SETFD, FD_CLOEXEC);
}

int cti_diag_fd(void)
{
	return (g_diag_fd);
}

void cti_stderr_capture_enter(void)
{
	g_stderr_capture_depth++;
}

void cti_stderr_capture_leave(void)
{
	if (g_stderr_capture_depth > 0)
		g_stderr_capture_depth--;
	if (g_stderr_capture_depth == 0)
		cti_diag_close();
}

bool cti_stderr_captured(void)
{
	return (g_stderr_capture_depth > 0);
}

void cti_assert_vprint(const char *err_msg, va_list args)
{
	int saved_errno;
	int fd;

	// fflush() and vdprintf() may change errno even when they fail: the
	// diagnostic must not overwrite the error state the assertion inspected.
	saved_errno = errno;
	if (err_msg)
	{
		(void)fflush(stderr);
		fd = cti_stderr_captured() ? cti_diag_fd() : STDERR_FILENO;
		if (fd != -1)
			(void)vdprintf(fd, err_msg, args);
	}
	errno = saved_errno;
}
