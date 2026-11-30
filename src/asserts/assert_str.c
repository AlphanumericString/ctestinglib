#include <string.h>

#define CTESTS_INTERNAL
#include "ct_internal.h"

// NULL-safe comparison. Two NULL pointers are equal and a NULL pointer is
// different from any valid string. strcmp() is only called when both pointers
// are non-NULL.
static bool cti_str_equal(const char *s1, const char *s2)
{
	if (s1 == s2)
		return (true);
	if (!s1 || !s2)
		return (false);
	return (strcmp(s1, s2) == 0);
}

/// @brief Check that two strings are equal.
/// @details The comparison is NULL-safe: two NULL pointers are equal and a
/// NULL pointer differs from a non-NULL string. strcmp() is only called when
/// both strings are valid and NUL terminated.
/// @param s1 First string, possibly NULL.
/// @param s2 Second string, possibly NULL.
/// @param err_msg printf-like format string printed on failure, or NULL to
/// print nothing.
/// @param ... Optional arguments for @p err_msg.
/// @return 0 when the strings are equal, 1 otherwise.
int ct_assert_str_eq(const char *s1, const char *s2, const char *err_msg, ...)
{
	va_list args;
	int		ret;

	va_start(args, err_msg);
	ret = ct_assert_true_v(cti_str_equal(s1, s2), err_msg, args);
	va_end(args);
	return (ret);
}

/// @brief Check that two strings are different.
/// @details The comparison is NULL-safe: two NULL pointers are equal and a
/// NULL pointer differs from a non-NULL string. strcmp() is only called when
/// both strings are valid and NUL terminated.
/// @param s1 First string, possibly NULL.
/// @param s2 Second string, possibly NULL.
/// @param err_msg printf-like format string printed on failure, or NULL to
/// print nothing.
/// @param ... Optional arguments for @p err_msg.
/// @return 0 when the strings differ, 1 otherwise.
int ct_assert_str_neq(const char *s1, const char *s2, const char *err_msg, ...)
{
	va_list args;
	int		ret;

	va_start(args, err_msg);
	ret = ct_assert_true_v(!cti_str_equal(s1, s2), err_msg, args);
	va_end(args);
	return (ret);
}
