#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define CTESTS_INTERNAL
#define CTESTS_INTERNAL_TESTS
#include "ct_internal.h"

// fixture state driven through the hook argument
typedef struct s_hook_state
{
	int	 setup_calls;
	int	 teardown_calls;
	bool fixture;
} t_hook_state;

static t_hook_state g_state;

static int hook_setup(void *arg)
{
	t_hook_state *state = arg;

	state->setup_calls++;
	state->fixture = true;
	return (EXIT_SUCCESS);
}

static int hook_setup_fail(void *arg)
{
	t_hook_state *state = arg;

	state->setup_calls++;
	return (EXIT_FAILURE);
}

static int hook_teardown(void *arg)
{
	t_hook_state *state = arg;

	state->teardown_calls++;
	state->fixture = false;
	return (EXIT_SUCCESS);
}

static int hook_teardown_fail(void *arg)
{
	t_hook_state *state = arg;

	state->teardown_calls++;
	return (EXIT_FAILURE);
}

// succeeds only when the parent module's setup ran before the test
static int test_fixture_present(void)
{
	if (g_state.fixture == true)
		return (EXIT_SUCCESS);
	return (42);
}

// succeeds only when no parent setup runs before the test
static int test_fixture_absent(void)
{
	if (g_state.fixture == false)
		return (EXIT_SUCCESS);
	return (43);
}

static int test_pass(void)
{
	return (EXIT_SUCCESS);
}

// a hook returning an assertion result keeps the usual meaning: 0 on success
static int hook_assert_setup(void *arg)
{
	t_hook_state *state = arg;

	state->setup_calls++;
	state->fixture = true;
	return (ct_assert_true(state == &g_state, "unexpected setup argument\n"));
}

static int hook_assert_teardown(void *arg)
{
	t_hook_state *state = arg;

	state->teardown_calls++;
	state->fixture = false;
	return (
		ct_assert_true(state == &g_state, "unexpected teardown argument\n"));
}

static t_module *g_assert_fail_module;

static int hook_assert_setup_fail(void *arg)
{
	(void)arg;
	return (ct_assert_true(false, "assertion failed in setup hook\n"));
}

static int run_assert_fail_module(void)
{
	return (ct_module_run(g_assert_fail_module));
}

static void reset_hooks(void)
{
	g_state = (t_hook_state){0};
}

static int check_setters(void)
{
	t_module *m;
	int		  marker;

	marker = 0;
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(NULL, hook_setup, &marker);
	ct_module_set_teardown(NULL, hook_teardown, &marker);
	ct_module_set_hooks_wrap_submodules(NULL, true);
	if (m->setup_function != NULL || m->setup_arg != NULL ||
		m->teardown_function != NULL || m->teardown_arg != NULL ||
		ct_module_get_hooks_wrap_submodules(NULL) != false)
		return (ct_module_destroy(m), 2);
	ct_module_set_setup(m, hook_setup, &marker);
	ct_module_set_teardown(m, hook_teardown, &marker);
	if (m->setup_function != hook_setup || m->setup_arg != &marker ||
		m->teardown_function != hook_teardown || m->teardown_arg != &marker ||
		ct_module_get_hooks_wrap_submodules(m) != false)
		return (ct_module_destroy(m), 3);
	// removing a hook also clears its argument
	ct_module_set_setup(m, NULL, &marker);
	ct_module_set_teardown(m, NULL, &marker);
	if (m->setup_function != NULL || m->setup_arg != NULL ||
		m->teardown_function != NULL || m->teardown_arg != NULL)
		return (ct_module_destroy(m), 4);
	ct_module_set_hooks_wrap_submodules(m, true);
	if (ct_module_get_hooks_wrap_submodules(m) != true)
		return (ct_module_destroy(m), 5);
	ct_module_set_hooks_wrap_submodules(m, false);
	if (ct_module_get_hooks_wrap_submodules(m) != false)
		return (ct_module_destroy(m), 6);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

static int check_normal_run(void)
{
	t_module *m;
	int		  ret;

	reset_hooks();
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, hook_setup, &g_state);
	ct_module_set_teardown(m, hook_teardown, &g_state);
	ct_module_taddf(m, test_fixture_present, "present");
	ret = ct_module_run(m);
	if (ret != EXIT_SUCCESS || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || m->tests_passed != 1 ||
		g_state.fixture != false)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

static int check_setup_failure(void)
{
	t_module *m;
	t_test	 *t;
	int		  ret;

	reset_hooks();
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, hook_setup_fail, &g_state);
	ct_module_set_teardown(m, hook_teardown, &g_state);
	ct_module_taddf(m, test_fixture_present, "present");
	ret = ct_module_run(m);
	t = m->tests_list->data;
	if (ret != EXIT_FAILURE || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || m->tests_passed != 0 ||
		t->return_value != 0)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

static int check_teardown_failure(void)
{
	t_module *m;
	int		  ret;

	reset_hooks();
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, hook_setup, &g_state);
	ct_module_set_teardown(m, hook_teardown_fail, &g_state);
	ct_module_taddf(m, test_fixture_present, "present");
	ret = ct_module_run(m);
	if (ret != EXIT_FAILURE || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || m->tests_passed != 1)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

// a hook may return an assertion result directly: 0 means success
static int check_assert_in_hook(void)
{
	t_module *m;
	int		  ret;

	reset_hooks();
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, hook_assert_setup, &g_state);
	ct_module_set_teardown(m, hook_assert_teardown, &g_state);
	ct_module_taddf(m, test_fixture_present, "present");
	ret = ct_module_run(m);
	if (ret != EXIT_SUCCESS || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || m->tests_passed != 1 ||
		g_state.fixture != false)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

// a failed assertion in a hook fails the module like any other non-zero return
static int check_assert_failure_in_hook(void)
{
	char buf[64];
	int	 run_ret;

	g_assert_fail_module = NULL;
	ct_module_init(&g_assert_fail_module, "hooks", "hooks test");
	if (!g_assert_fail_module)
		return (1);
	ct_module_set_setup(g_assert_fail_module, hook_assert_setup_fail, NULL);
	ct_module_taddf(g_assert_fail_module, test_pass, "skipped");
	run_ret = EXIT_SUCCESS;
	if (ctit_assert_stderr(run_assert_fail_module, false, buf, sizeof(buf),
						   &run_ret) != 0)
		return (ct_module_destroy(g_assert_fail_module), 2);
	if (run_ret != EXIT_FAILURE ||
		strcmp(buf, "assertion failed in setup hook\n") != 0 ||
		g_assert_fail_module->tests_passed != 0)
		return (ct_module_destroy(g_assert_fail_module), 3);
	ct_module_destroy(g_assert_fail_module);
	return (EXIT_SUCCESS);
}

static int check_default_order(void)
{
	t_module *p;
	t_module *s;
	int		  ret;

	reset_hooks();
	ct_module_init(&p, "parent", "parent module");
	ct_module_init(&s, "sub", "submodule");
	if (!p || !s)
		return (ct_module_destroy(p), ct_module_destroy(s), 1);
	ct_module_set_setup(p, hook_setup, &g_state);
	ct_module_set_teardown(p, hook_teardown, &g_state);
	ct_module_taddf(p, test_fixture_present, "parent test");
	ct_module_taddf(s, test_fixture_absent, "sub test");
	ct_module_add_sub(p, s);
	ret = ct_module_run(p);
	if (ret != EXIT_SUCCESS || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || p->tests_passed != 1 ||
		s->tests_passed != 1 || p->module_passed != 1 ||
		g_state.fixture != false)
		return (ct_module_destroy(p), 2);
	ct_module_destroy(p);
	return (EXIT_SUCCESS);
}

static int check_wrap_submodules(void)
{
	t_module *p;
	t_module *s;
	t_test	 *t;
	int		  ret;

	reset_hooks();
	ct_module_init(&p, "parent", "parent module");
	ct_module_init(&s, "sub", "submodule");
	if (!p || !s)
		return (ct_module_destroy(p), ct_module_destroy(s), 1);
	ct_module_set_setup(p, hook_setup, &g_state);
	ct_module_set_teardown(p, hook_teardown, &g_state);
	ct_module_set_hooks_wrap_submodules(p, true);
	ct_module_taddf(s, test_fixture_present, "sub test");
	ct_module_add_sub(p, s);
	ret = ct_module_run(p);
	t = s->tests_list->data;
	if (ret != EXIT_SUCCESS || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || s->tests_passed != 1 ||
		p->module_passed != 1 || t->return_value != EXIT_SUCCESS ||
		g_state.fixture != false)
		return (ct_module_destroy(p), 2);
	ct_module_destroy(p);
	return (EXIT_SUCCESS);
}

static int check_wrap_setup_failure(void)
{
	t_module *p;
	t_module *s;
	t_test	 *pt;
	t_test	 *st;
	int		  ret;

	reset_hooks();
	ct_module_init(&p, "parent", "parent module");
	ct_module_init(&s, "sub", "submodule");
	if (!p || !s)
		return (ct_module_destroy(p), ct_module_destroy(s), 1);
	ct_module_set_setup(p, hook_setup_fail, &g_state);
	ct_module_set_teardown(p, hook_teardown, &g_state);
	ct_module_set_hooks_wrap_submodules(p, true);
	ct_module_taddf(p, test_fixture_present, "parent test");
	ct_module_taddf(s, test_fixture_present, "sub test");
	ct_module_add_sub(p, s);
	ret = ct_module_run(p);
	pt = p->tests_list->data;
	st = s->tests_list->data;
	if (ret != EXIT_FAILURE || g_state.setup_calls != 1 ||
		g_state.teardown_calls != 1 || p->tests_passed != 0 ||
		s->tests_passed != 0 || p->module_passed != 0 ||
		pt->return_value != 0 || st->return_value != 0)
		return (ct_module_destroy(p), 2);
	ct_module_destroy(p);
	return (EXIT_SUCCESS);
}

// hooks that only record the argument they received
static void *g_setup_arg_seen;
static void *g_teardown_arg_seen;

static int record_setup(void *arg)
{
	g_setup_arg_seen = arg;
	return (EXIT_SUCCESS);
}

static int record_setup_fail(void *arg)
{
	g_setup_arg_seen = arg;
	return (EXIT_FAILURE);
}

static int record_teardown(void *arg)
{
	g_teardown_arg_seen = arg;
	return (EXIT_SUCCESS);
}

static int check_arg_identity(void)
{
	t_module *m;
	int		  marker;
	int		  ret;

	reset_hooks();
	g_setup_arg_seen = NULL;
	g_teardown_arg_seen = NULL;
	marker = 7;
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, record_setup, &marker);
	ct_module_set_teardown(m, record_teardown, &marker);
	ct_module_taddf(m, test_fixture_absent, "no fixture");
	ret = ct_module_run(m);
	if (ret != EXIT_SUCCESS || g_setup_arg_seen != &marker ||
		g_teardown_arg_seen != &marker || m->setup_arg != &marker ||
		m->teardown_arg != &marker || m->tests_passed != 1)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

// the same setup/teardown pair serves two modules with one fixture each
static int check_reuse_across_modules(void)
{
	t_module	*root;
	t_module	*a;
	t_module	*b;
	t_hook_state fa = {0};
	t_hook_state fb = {0};
	int			 ret;

	ct_module_init(&root, "root", "reuse root");
	ct_module_init(&a, "a", "first fixture");
	ct_module_init(&b, "b", "second fixture");
	if (!root || !a || !b)
		return (ct_module_destroy(root), ct_module_destroy(a),
				ct_module_destroy(b), 1);
	ct_module_set_setup(a, hook_setup, &fa);
	ct_module_set_teardown(a, hook_teardown, &fa);
	ct_module_set_setup(b, hook_setup, &fb);
	ct_module_set_teardown(b, hook_teardown, &fb);
	ct_module_taddf(a, test_pass, "fixture a");
	ct_module_taddf(b, test_pass, "fixture b");
	ct_module_add_sub(root, a);
	ct_module_add_sub(root, b);
	ret = ct_module_run(root);
	if (ret != EXIT_SUCCESS || fa.setup_calls != 1 || fa.teardown_calls != 1 ||
		fb.setup_calls != 1 || fb.teardown_calls != 1 || a->tests_passed != 1 ||
		b->tests_passed != 1 || root->module_passed != 2)
		return (ct_module_destroy(root), 2);
	ct_module_destroy(root);
	return (EXIT_SUCCESS);
}

// a failing setup still lets the teardown release the same fixture
static int check_arg_after_setup_failure(void)
{
	t_module *m;
	int		  marker;
	int		  ret;

	g_setup_arg_seen = NULL;
	g_teardown_arg_seen = NULL;
	marker = 3;
	ct_module_init(&m, "hooks", "hooks test");
	if (!m)
		return (1);
	ct_module_set_setup(m, record_setup_fail, &marker);
	ct_module_set_teardown(m, record_teardown, &marker);
	ct_module_taddf(m, test_pass, "skipped");
	ret = ct_module_run(m);
	if (ret != EXIT_FAILURE || g_setup_arg_seen != &marker ||
		g_teardown_arg_seen != &marker || m->tests_passed != 0)
		return (ct_module_destroy(m), 2);
	ct_module_destroy(m);
	return (EXIT_SUCCESS);
}

// a wrapped subtree receives the fixture prepared from the parent's argument
static t_hook_state g_wrap_state;

static int test_wrap_fixture_present(void)
{
	if (g_wrap_state.fixture == true)
		return (EXIT_SUCCESS);
	return (44);
}

static int check_wrap_arg(void)
{
	t_module *p;
	t_module *s;
	int		  ret;

	g_wrap_state = (t_hook_state){0};
	ct_module_init(&p, "parent", "parent module");
	ct_module_init(&s, "sub", "submodule");
	if (!p || !s)
		return (ct_module_destroy(p), ct_module_destroy(s), 1);
	ct_module_set_setup(p, hook_setup, &g_wrap_state);
	ct_module_set_teardown(p, hook_teardown, &g_wrap_state);
	ct_module_set_hooks_wrap_submodules(p, true);
	ct_module_taddf(s, test_wrap_fixture_present, "sub test");
	ct_module_add_sub(p, s);
	ret = ct_module_run(p);
	if (ret != EXIT_SUCCESS || g_wrap_state.setup_calls != 1 ||
		g_wrap_state.teardown_calls != 1 || s->tests_passed != 1 ||
		g_wrap_state.fixture != false)
		return (ct_module_destroy(p), 2);
	ct_module_destroy(p);
	return (EXIT_SUCCESS);
}

int ctit_module_hooks(void)
{
	int ret;

	ret = check_setters();
	if (ret == EXIT_SUCCESS)
		ret = check_normal_run();
	if (ret == EXIT_SUCCESS)
		ret = check_setup_failure();
	if (ret == EXIT_SUCCESS)
		ret = check_teardown_failure();
	if (ret == EXIT_SUCCESS)
		ret = check_assert_in_hook();
	if (ret == EXIT_SUCCESS)
		ret = check_assert_failure_in_hook();
	if (ret == EXIT_SUCCESS)
		ret = check_default_order();
	if (ret == EXIT_SUCCESS)
		ret = check_wrap_submodules();
	if (ret == EXIT_SUCCESS)
		ret = check_wrap_setup_failure();
	return (ret);
}

int ctit_module_hook_args(void)
{
	int ret;

	ret = check_arg_identity();
	if (ret == EXIT_SUCCESS)
		ret = check_reuse_across_modules();
	if (ret == EXIT_SUCCESS)
		ret = check_arg_after_setup_failure();
	if (ret == EXIT_SUCCESS)
		ret = check_wrap_arg();
	return (ret);
}
