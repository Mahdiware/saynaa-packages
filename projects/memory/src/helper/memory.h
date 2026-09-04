#ifndef SAYNAA_MEMORY_H
#define SAYNAA_MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


/* ============================================================
 * Library
 * ============================================================
 */

bool memory_is_library_loaded(
    const char *library
);

uintptr_t memory_get_library_base(
    const char *library
);

uintptr_t memory_get_address(
    const char *library,
    uintptr_t offset
);


/* ============================================================
 * Symbols
 * ============================================================
 */

uintptr_t memory_resolve_symbol(
    const char *library,
    const char *symbol
);


/* ============================================================
 * Hooks
 * ============================================================
 */

/*
 * Install a hook.
 *
 * The original/trampoline is stored internally for this
 * particular hook.
 *
 * If original != NULL, the trampoline is also returned there.
 */
bool memory_hook(
    uintptr_t address,
    void *replacement,
    void **original
);


/*
 * Same as memory_hook(), but does not return the trampoline.
 * The trampoline is still stored internally.
 */
bool memory_hook_no_original(
    uintptr_t address,
    void *replacement
);


/*
 * Hook using library + offset.
 */
bool memory_hook_offset(
    const char *library,
    uintptr_t offset,
    void *replacement,
    void **original
);


bool memory_hook_offset_no_original(
    const char *library,
    uintptr_t offset,
    void *replacement
);


/*
 * Hook exported symbol.
 */
bool memory_hook_symbol(
    const char *library,
    const char *symbol,
    void *replacement,
    void **original
);


bool memory_hook_symbol_no_original(
    const char *library,
    const char *symbol,
    void *replacement
);


/* ============================================================
 * Hook state
 * ============================================================
 *
 * IMPORTANT:
 *
 * This controls your replacement's behavior.
 * It does NOT uninstall the inline hook.
 */


/*
 * Enable custom hook behavior.
 */
bool memory_hook_enable(
    uintptr_t address
);


/*
 * Disable custom hook behavior.
 *
 * Your replacement should then call the original trampoline.
 */
bool memory_hook_disable(
    uintptr_t address
);


/*
 * Equivalent to enable/disable.
 */
bool memory_hook_set_enabled(
    uintptr_t address,
    bool enabled
);


/*
 * Query hook state.
 */
bool memory_hook_is_enabled(
    uintptr_t address
);


/*
 * Check whether a hook exists.
 */
bool memory_is_hooked(
    uintptr_t address
);


/* ============================================================
 * Hook original / user data
 * ============================================================
 */

/*
 * Retrieve the original/trampoline belonging to this hook.
 */
bool memory_get_hook_original(
    uintptr_t address,
    void **original
);


/*
 * Store arbitrary user data for this particular hook.
 *
 * Example:
 *
 *     memory_hook_set_user_data(
 *         address,
 *         &my_data
 *     );
 */
bool memory_hook_set_user_data(
    uintptr_t address,
    void *user_data
);


/*
 * Retrieve arbitrary user data for this particular hook.
 */
void *memory_hook_get_user_data(
    uintptr_t address
);


/* ============================================================
 * Patches
 * ============================================================
 */

/*
 * Apply patch at library + offset.
 */
bool memory_patch(
    const char *library,
    uintptr_t offset,
    const char *hex_bytes
);


/*
 * Enable / disable patch.
 *
 * true  = apply
 * false = restore
 */
bool memory_patch_switch(
    const char *library,
    uintptr_t offset,
    const char *hex_bytes,
    bool enabled
);


/*
 * Restore patch.
 */
bool memory_restore(
    const char *library,
    uintptr_t offset
);


/*
 * Apply / restore patch at absolute address.
 */
bool memory_patch_address(
    uintptr_t address,
    const char *hex_bytes,
    bool enabled
);


/*
 * Restore patch at absolute address.
 */
bool memory_restore_address(
    uintptr_t address
);


/*
 * Check whether a patch exists.
 */
bool memory_is_patched(
    uintptr_t address
);


/*
 * Check whether an existing patch is currently applied.
 */
bool memory_patch_is_enabled(
    uintptr_t address
);


/* ============================================================
 * Symbol patches
 * ============================================================
 */

bool memory_patch_symbol(
    const char *library,
    const char *symbol,
    const char *hex_bytes
);


bool memory_patch_symbol_switch(
    const char *library,
    const char *symbol,
    const char *hex_bytes,
    bool enabled
);


bool memory_restore_symbol(
    const char *library,
    const char *symbol
);


/* ============================================================
 * Global cleanup
 * ============================================================
 *
 * Patches:
 *     restore + remove bookkeeping
 *
 * Hooks:
 *     disable logical behavior + remove bookkeeping
 *
 * The actual inline hook remains installed because the
 * selected backend does not provide an unhook operation.
 */


/*
 * Restore every patch and clear patch storage.
 */
void memory_restore_all_patches(void);


/*
 * Disable every hook.
 *
 * This does NOT uninstall the inline hooks.
 */
void memory_disable_all_hooks(void);


#ifdef __cplusplus
}
#endif

#endif /* SAYNAA_MEMORY_H */