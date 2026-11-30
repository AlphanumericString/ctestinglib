#ifndef CT_ASSERT_H
#define CT_ASSERT_H

#include <stddef.h>
#include <stdbool.h>

#if defined(__GNUC__) || defined(__clang__)
#define CT_ATTR_PRINTF(fmt_idx, arg_idx)                                       \
	__attribute__((format(printf, fmt_idx, arg_idx)))
#else
#define CT_ATTR_PRINTF(fmt_idx, arg_idx)
#endif

/**
 * @file ct_assert.h
 * @brief Assertions for test functions.
 *
 * Every assertion returns 0 on success and 1 on failure, so a test function
 * can simply return the result of the assertion it wants to check:
 *
 * @code
 * int my_test(void)
 * {
 *     return (ct_assert_true(1 + 1 == 2, "1 + 1 should equal 2\n"));
 * }
 * @endcode
 *
 * @c err_msg is a printf-like format string (it may be NULL to print nothing)
 * whose optional arguments are printed on stderr when the assertion fails.
 * Format and argument mismatches are rejected at compile time when the
 * compiler supports the printf format attribute.
 * An active ct_capture on stderr does not swallow those diagnostics: the
 * library writes them to the stderr it saved before the capture started. If
 * that descriptor can not be saved, the message is skipped instead of being
 * written into the capture. Diagnostics preserve the @c errno value the
 * assertion was called with, even when writing the message fails.
 *
 * String assertions are NULL-safe. Two NULL pointers are considered equal and
 * a NULL pointer is considered different from a non-NULL string. The library
 * does not replace NULL pointers passed to a @c %s conversion in @c err_msg:
 * that remains the caller's responsibility.
 */

int ct_assert_true(bool condition, const char *err_msg, ...)
	CT_ATTR_PRINTF(2, 3);
int ct_assert_false(bool condition, const char *err_msg, ...)
	CT_ATTR_PRINTF(2, 3);

int ct_assert_str_eq(const char *s1, const char *s2, const char *err_msg, ...)
	CT_ATTR_PRINTF(3, 4);
int ct_assert_str_neq(const char *s1, const char *s2, const char *err_msg, ...)
	CT_ATTR_PRINTF(3, 4);

#endif /* CT_ASSERT_H */
