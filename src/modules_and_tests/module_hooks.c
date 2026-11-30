#define CTESTS_INTERNAL
#include "ct_internal.h"

/// @brief Set the setup hook of a module.
/// @details The hook is called once before the module's tests are run, after
/// every submodule has been run by default. It runs in the parent process, so
/// the forked tests inherit the state it prepared. Returning 0 means success,
/// like a test and ct_assert_*(); a non-zero value marks the module as failed
/// and skips its tests. The teardown hook still runs.
/// @param module Module to configure, NULL is accepted.
/// @param setup Function called before the tests, or NULL to remove the hook.
/// @param arg Argument passed to @p setup, may be NULL. It must outlive the
/// module run; the library never owns nor frees it. Removing the hook (NULL
/// @p setup) also clears the stored argument.
void ct_module_set_setup(t_module *module, t_module_hook setup, void *arg)
{
	if (!module)
		return;
	module->setup_function = setup;
	module->setup_arg = setup ? arg : NULL;
}

/// @brief Set the teardown hook of a module.
/// @details The hook is called once after the module's last test, whether the
/// tests passed or not. It runs in the parent process, so it can not observe
/// the changes a test made to its own memory. Returning a non-zero value marks
/// the module as failed.
/// @param module Module to configure, NULL is accepted.
/// @param teardown Function called after the tests, or NULL to remove the
/// hook.
/// @param arg Argument passed to @p teardown, may be NULL. It must outlive the
/// module run; the library never owns nor frees it. Removing the hook (NULL
/// @p teardown) also clears the stored argument.
void ct_module_set_teardown(t_module *module, t_module_hook teardown, void *arg)
{
	if (!module)
		return;
	module->teardown_function = teardown;
	module->teardown_arg = teardown ? arg : NULL;
}

/// @brief Make a module's hooks wrap its whole subtree.
/// @details By default the setup hook runs after the submodules, so it only
/// covers the module's own tests. When @p enabled is true, setup runs before
/// the submodules and teardown after the module's own tests, so the same
/// fixture covers the whole subtree. A setup failure then skips the submodules
/// as well; teardown still runs.
/// @note This only changes ct_module_run() and ct_module_run_args():
/// ct_module_run_self_tests() never runs submodules.
/// @param module Module to configure, NULL is accepted.
/// @param enabled true to make the hooks wrap the subtree, false for the
/// default behavior.
void ct_module_set_hooks_wrap_submodules(t_module *module, bool enabled)
{
	if (!module)
		return;
	module->hooks_wrap_submodules = enabled;
}

/// @brief Get the subtree hook setting of a module.
/// @param module Module to query, may be NULL.
/// @return true when the module's hooks wrap its subtree, false otherwise or
/// when @p module is NULL.
bool ct_module_get_hooks_wrap_submodules(const t_module *module)
{
	if (!module)
		return (false);
	return (module->hooks_wrap_submodules);
}
