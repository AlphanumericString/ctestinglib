#include <string.h>
#include <unistd.h>

#define CTESTS_INTERNAL_TESTS
#include "ct_internal.h"

#define EXP_BUF 16

static int str_eq_calls(void)
{
	ct_assert_str_eq("a", "b", "1\n");
	ct_assert_str_eq("a", "a", "2\n");
	ct_assert_str_eq("a", "b", NULL);
	ct_assert_str_eq("a", "a", NULL);
	ct_assert_str_eq(NULL, NULL, "3\n");
	ct_assert_str_eq(NULL, "a", "4\n");
	ct_assert_str_eq("a", NULL, "5\n");
	return (0);
}

static int str_neq_calls(void)
{
	ct_assert_str_neq("a", "b", "1\n");
	ct_assert_str_neq("a", "a", "2\n");
	ct_assert_str_neq("a", "b", NULL);
	ct_assert_str_neq("a", "a", NULL);
	ct_assert_str_neq(NULL, NULL, "3\n");
	ct_assert_str_neq(NULL, "a", "4\n");
	ct_assert_str_neq("a", NULL, "5\n");
	return (0);
}

int ctit_streq(void)
{
	char buf[EXP_BUF];
	int	 ret;

	if (ctit_assert_stderr(str_eq_calls, true, buf, sizeof(buf), &ret) != 0)
		return (1);
	if (ret != 0 || strcmp(buf, "1\n4\n5\n") != 0)
		return (2);
	if (ct_assert_str_eq(NULL, NULL, NULL) != 0)
		return (3);
	if (ct_assert_str_eq(NULL, "a", NULL) != 1)
		return (4);
	if (ct_assert_str_eq("a", NULL, NULL) != 1)
		return (5);
	return (0);
}

int ctit_strne(void)
{
	char buf[EXP_BUF];
	int	 ret;

	if (ctit_assert_stderr(str_neq_calls, false, buf, sizeof(buf), &ret) != 0)
		return (1);
	if (ret != 0 || strcmp(buf, "2\n3\n") != 0)
		return (2);
	if (ct_assert_str_neq(NULL, NULL, NULL) != 1)
		return (3);
	if (ct_assert_str_neq(NULL, "a", NULL) != 0)
		return (4);
	if (ct_assert_str_neq("a", NULL, NULL) != 0)
		return (5);
	return (0);
}
