#include <string.h>
#include <unistd.h>

#define CTESTS_INTERNAL_TESTS
#include "ct_internal.h"

#define EXP_TRUE "24"
#define EXP_FALSE "13"
#define EXP_PRINT_ARG "12 - blue - ff\n"
#define EXP_BUF 64

static int true_calls(void)
{
	int ret;

	ret = 0;
	ret += ct_assert_true(true, "1");
	ret += ct_assert_true(false, "2");
	ret += ct_assert_true(true, "%d", 3);
	ret += ct_assert_true(false, "%d", 4);
	ret += ct_assert_true(false, "%d - %s - %x\n", 12, "blue", 0xFF);
	return (ret);
}

static int false_calls(void)
{
	int ret;

	ret = 0;
	ret += ct_assert_false(true, "1");
	ret += ct_assert_false(false, "2");
	ret += ct_assert_false(true, "%d", 3);
	ret += ct_assert_false(false, "%d", 4);
	ret += ct_assert_false(true, "%d - %s - %x\n", 12, "blue", 0xFF);
	return (ret);
}

static int stdout_captured_calls(void)
{
	t_capture *out;
	int		   ret;

	out = ct_capture_create(STDOUT_FILENO);
	if (!out)
		return (2);
	ret = ct_assert_true(false, "stdout must not capture this\n");
	if (ct_capture_compare(out, "") != 0)
		ret = 3;
	ct_capture_destroy(out);
	return (ret);
}

static int nested_stderr_calls(void)
{
	t_capture *inner;
	int		   ret;

	inner = ct_capture_create(STDERR_FILENO);
	if (!inner)
		return (2);
	ret = ct_assert_true(false, "nested stderr must not capture this\n");
	if (ct_capture_compare(inner, "") != 0)
		ret = 3;
	ct_capture_destroy(inner);
	return (ret);
}

int ctit_true(void)
{
	char buf[EXP_BUF];
	int	 ret;

	if (ct_assert_true(false, NULL) == 0 || ct_assert_true(true, NULL) != 0)
		return (1);
	if (ctit_assert_stderr(true_calls, true, buf, sizeof(buf), &ret) != 0)
		return (2);
	if (ret != 3 || strcmp(buf, EXP_TRUE EXP_PRINT_ARG) != 0)
		return (3);
	// The same output is printed when stderr is not captured at all.
	if (ctit_assert_stderr(true_calls, false, buf, sizeof(buf), &ret) != 0)
		return (4);
	if (ret != 3 || strcmp(buf, EXP_TRUE EXP_PRINT_ARG) != 0)
		return (5);
	return (0);
}

int ctit_false(void)
{
	char buf[EXP_BUF];
	int	 ret;

	if (ct_assert_false(true, NULL) == 0 || ct_assert_false(false, NULL) != 0)
		return (1);
	if (ctit_assert_stderr(false_calls, true, buf, sizeof(buf), &ret) != 0)
		return (2);
	if (ret != 3 || strcmp(buf, EXP_FALSE EXP_PRINT_ARG) != 0)
		return (3);
	return (0);
}

int ctit_assert_capture(void)
{
	char buf[EXP_BUF];
	int	 ret;

	if (ctit_assert_stderr(stdout_captured_calls, true, buf, sizeof(buf),
						   &ret) != 0)
		return (1);
	if (ret != 1 || strcmp(buf, "stdout must not capture this\n") != 0)
		return (2);
	if (ctit_assert_stderr(nested_stderr_calls, true, buf, sizeof(buf), &ret) !=
		0)
		return (3);
	if (ret != 1 || strcmp(buf, "nested stderr must not capture this\n") != 0)
		return (4);
	return (0);
}
