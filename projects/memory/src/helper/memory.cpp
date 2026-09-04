#include "memory.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <list>
#include <mutex>
#include <string>

#include <dlfcn.h>
#include <link.h>

#include "../KittyMemory/MemoryPatch.h"


/*
 * ============================================================
 * Hook backend
 * ============================================================
 */

#if defined(__aarch64__)

#include "../And64InlineHook/And64InlineHook.hpp"

#else

#include "../Substrate/SubstrateHook.h"
#include "../Substrate/CydiaSubstrate.h"

#endif


namespace memory {


/* ============================================================
 * Global lock
 * ============================================================
 */

static std::mutex g_mutex;


/* ============================================================
 * Patch storage
 * ============================================================
 */

struct PatchEntry {
    uintptr_t address;

    /*
     * MemoryPatch internally remembers the original bytes.
     */
    MemoryPatch patch;

    /*
     * Keep the original patch string so we can detect an attempt
     * to reuse the same address with different patch bytes.
     */
    std::string hex_bytes;

    bool applied;
};


/*
 * list gives stable node addresses.
 */
static std::list<PatchEntry> g_patches;


/* ============================================================
 * Hook storage
 * ============================================================
 */

struct HookEntry {

    /*
     * Address of the original target.
     */
    uintptr_t address;

    /*
     * Replacement supplied to the backend.
     */
    void *replacement;

    /*
     * Backend-generated trampoline.
     */
    void *original;

    /*
     * Arbitrary per-hook user data.
     */
    void *user_data;

    /*
     * Logical state.
     *
     * true:
     *     replacement should use modified behavior.
     *
     * false:
     *     replacement should forward to original.
     */
    bool enabled;

    /*
     * Hook was installed.
     */
    bool installed;
};


/*
 * Stable storage for hook entries.
 */
static std::list<HookEntry> g_hooks;


/* ============================================================
 * Patch lookup
 * ============================================================
 */

static PatchEntry *find_patch_locked(
    uintptr_t address
)
{
    for (PatchEntry &entry : g_patches) {

        if (entry.address == address) {
            return &entry;
        }
    }

    return nullptr;
}


/* ============================================================
 * Hook lookup
 * ============================================================
 */

static HookEntry *find_hook_locked(
    uintptr_t address
)
{
    for (HookEntry &entry : g_hooks) {

        if (entry.address == address) {
            return &entry;
        }
    }

    return nullptr;
}


/* ============================================================
 * Library lookup
 * ============================================================
 */

struct LibrarySearchData {
    const char *name;
    uintptr_t base;
};


static int library_callback(
    struct dl_phdr_info *info,
    size_t,
    void *data
)
{
    LibrarySearchData *search =
        static_cast<LibrarySearchData *>(data);


    if (!info->dlpi_name) {
        return 0;
    }


    /*
     * Exact match.
     */
    if (std::strcmp(
            info->dlpi_name,
            search->name
        ) == 0)
    {
        search->base =
            static_cast<uintptr_t>(
                info->dlpi_addr
            );

        return 1;
    }


    /*
     * Basename match.
     *
     * /data/app/.../libfoo.so
     *
     * matches:
     *
     * libfoo.so
     */
    const char *slash =
        std::strrchr(
            info->dlpi_name,
            '/'
        );


    if (slash) {

        const char *basename =
            slash + 1;


        if (std::strcmp(
                basename,
                search->name
            ) == 0)
        {
            search->base =
                static_cast<uintptr_t>(
                    info->dlpi_addr
                );

            return 1;
        }
    }


    return 0;
}


/* ============================================================
 * Library base
 * ============================================================
 */

static uintptr_t get_library_base(
    const char *library
)
{
    if (!library || !library[0]) {
        return 0;
    }


    LibrarySearchData data;

    data.name = library;
    data.base = 0;


    dl_iterate_phdr(
        library_callback,
        &data
    );


    return data.base;
}


/* ============================================================
 * Address
 * ============================================================
 */

static uintptr_t get_address(
    const char *library,
    uintptr_t offset
)
{
    uintptr_t base =
        get_library_base(
            library
        );


    if (!base) {
        return 0;
    }


    return base + offset;
}


/* ============================================================
 * Symbol
 * ============================================================
 */

static uintptr_t resolve_symbol(
    const char *library,
    const char *symbol
)
{
    if (!library || !symbol) {
        return 0;
    }


    void *handle =
        dlopen(
            library,
            RTLD_NOW
        );


    if (!handle) {
        return 0;
    }


    void *address =
        dlsym(
            handle,
            symbol
        );


    dlclose(handle);


    return
        reinterpret_cast<uintptr_t>(
            address
        );
}


/* ============================================================
 * Create patch
 * ============================================================
 */

static PatchEntry *create_patch_locked(
    uintptr_t address,
    const char *hex_bytes
)
{
    if (!address || !hex_bytes) {
        return nullptr;
    }


    /*
     * Don't silently replace a patch that already exists with
     * different bytes.
     */
    PatchEntry *existing =
        find_patch_locked(address);


    if (existing) {

        if (existing->hex_bytes != hex_bytes) {
            return nullptr;
        }

        return existing;
    }


    MemoryPatch patch =
        MemoryPatch::createWithHex(
            address,
            std::string(hex_bytes)
        );


    if (!patch.isValid()) {
        return nullptr;
    }


    g_patches.push_back(
        PatchEntry{
            address,
            std::move(patch),
            std::string(hex_bytes),
            false
        }
    );


    return &g_patches.back();
}


/* ============================================================
 * Apply / restore patch
 * ============================================================
 */

static bool set_patch_locked(
    uintptr_t address,
    const char *hex_bytes,
    bool enabled
)
{
    if (!address) {
        return false;
    }


    PatchEntry *entry =
        find_patch_locked(address);


    /*
     * First use.
     */
    if (!entry) {

        if (!hex_bytes) {
            return false;
        }


        entry =
            create_patch_locked(
                address,
                hex_bytes
            );


        if (!entry) {
            return false;
        }
    }


    /*
     * Apply.
     */
    if (enabled) {

        if (entry->applied) {
            return true;
        }


        bool result =
            entry->patch.Modify();


        if (result) {
            entry->applied = true;
        }


        return result;
    }


    /*
     * Restore.
     */
    if (!entry->applied) {
        return true;
    }


    bool result =
        entry->patch.Restore();


    if (result) {
        entry->applied = false;
    }


    return result;
}


/* ============================================================
 * Install hook
 * ============================================================
 */

static bool install_hook_locked(
    uintptr_t address,
    void *replacement,
    void **original
)
{
    if (!address || !replacement) {
        return false;
    }


    /*
     * Check whether this address is already hooked.
     */
    HookEntry *existing =
        find_hook_locked(address);


    if (existing) {

        /*
         * Don't silently replace an existing replacement.
         */
        if (existing->replacement != replacement) {
            return false;
        }


        if (original) {
            *original = existing->original;
        }


        return true;
    }


    /*
     * Backend-created trampoline.
     */
    void *trampoline = nullptr;


#if defined(__aarch64__)

    A64HookFunction(
        reinterpret_cast<void *>(address),
        replacement,
        &trampoline
    );

#else

    MSHookFunction(
        reinterpret_cast<void *>(address),
        replacement,
        &trampoline
    );

#endif


    /*
     * Backend APIs used here don't provide a status return.
     *
     * Therefore we register the hook after calling them.
     */
    g_hooks.push_back(
        HookEntry{
            address,
            replacement,
            trampoline,
            nullptr,
            true,
            true
        }
    );


    if (original) {
        *original = trampoline;
    }


    return true;
}


/* ============================================================
 * Hook original
 * ============================================================
 */

static bool get_hook_original_locked(
    uintptr_t address,
    void **original
)
{
    if (!original) {
        return false;
    }


    *original = nullptr;


    HookEntry *entry =
        find_hook_locked(address);


    if (!entry || !entry->installed) {
        return false;
    }


    *original =
        entry->original;


    return true;
}


/* ============================================================
 * Hook enabled state
 * ============================================================
 */

static bool set_hook_enabled_locked(
    uintptr_t address,
    bool enabled
)
{
    HookEntry *entry =
        find_hook_locked(address);


    if (!entry || !entry->installed) {
        return false;
    }


    entry->enabled = enabled;

    return true;
}


/* ============================================================
 * Hook cleanup
 * ============================================================
 */

static void disable_all_hooks_locked()
{
    for (HookEntry &entry : g_hooks) {
        entry.enabled = false;
    }
}


/* ============================================================
 * Patch cleanup
 * ============================================================
 */

static void restore_all_patches_locked()
{
    for (PatchEntry &entry : g_patches) {

        if (!entry.applied) {
            continue;
        }


        if (entry.patch.Restore()) {
            entry.applied = false;
        }
    }
}


} /* namespace memory */


/*
 * ============================================================
 * C API
 * ============================================================
 */

extern "C" {


/* ============================================================
 * Library
 * ============================================================
 */

bool memory_is_library_loaded(
    const char *library
)
{
    return
        memory::get_library_base(
            library
        ) != 0;
}


uintptr_t memory_get_library_base(
    const char *library
)
{
    return
        memory::get_library_base(
            library
        );
}


uintptr_t memory_get_address(
    const char *library,
    uintptr_t offset
)
{
    return
        memory::get_address(
            library,
            offset
        );
}


/* ============================================================
 * Symbols
 * ============================================================
 */

uintptr_t memory_resolve_symbol(
    const char *library,
    const char *symbol
)
{
    return
        memory::resolve_symbol(
            library,
            symbol
        );
}


/* ============================================================
 * Hooks
 * ============================================================
 */

bool memory_hook(
    uintptr_t address,
    void *replacement,
    void **original
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    return
        memory::install_hook_locked(
            address,
            replacement,
            original
        );
}


bool memory_hook_no_original(
    uintptr_t address,
    void *replacement
)
{
    return
        memory_hook(
            address,
            replacement,
            nullptr
        );
}


bool memory_hook_offset(
    const char *library,
    uintptr_t offset,
    void *replacement,
    void **original
)
{
    uintptr_t address =
        memory::get_address(
            library,
            offset
        );


    if (!address) {
        return false;
    }


    return
        memory_hook(
            address,
            replacement,
            original
        );
}


bool memory_hook_offset_no_original(
    const char *library,
    uintptr_t offset,
    void *replacement
)
{
    return
        memory_hook_offset(
            library,
            offset,
            replacement,
            nullptr
        );
}


bool memory_hook_symbol(
    const char *library,
    const char *symbol,
    void *replacement,
    void **original
)
{
    uintptr_t address =
        memory::resolve_symbol(
            library,
            symbol
        );


    if (!address) {
        return false;
    }


    return
        memory_hook(
            address,
            replacement,
            original
        );
}


bool memory_hook_symbol_no_original(
    const char *library,
    const char *symbol,
    void *replacement
)
{
    return
        memory_hook_symbol(
            library,
            symbol,
            replacement,
            nullptr
        );
}


/* ============================================================
 * Hook state
 * ============================================================
 */

bool memory_hook_enable(
    uintptr_t address
)
{
    return
        memory_hook_set_enabled(
            address,
            true
        );
}


bool memory_hook_disable(
    uintptr_t address
)
{
    return
        memory_hook_set_enabled(
            address,
            false
        );
}


bool memory_hook_set_enabled(
    uintptr_t address,
    bool enabled
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    return
        memory::set_hook_enabled_locked(
            address,
            enabled
        );
}


bool memory_hook_is_enabled(
    uintptr_t address
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::HookEntry *entry =
        memory::find_hook_locked(
            address
        );


    if (!entry || !entry->installed) {
        return false;
    }


    return entry->enabled;
}


bool memory_is_hooked(
    uintptr_t address
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::HookEntry *entry =
        memory::find_hook_locked(
            address
        );


    return
        entry != nullptr &&
        entry->installed;
}


/* ============================================================
 * Hook original / user data
 * ============================================================
 */

bool memory_get_hook_original(
    uintptr_t address,
    void **original
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    return
        memory::get_hook_original_locked(
            address,
            original
        );
}


bool memory_hook_set_user_data(
    uintptr_t address,
    void *user_data
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::HookEntry *entry =
        memory::find_hook_locked(
            address
        );


    if (!entry) {
        return false;
    }


    entry->user_data = user_data;

    return true;
}


void *memory_hook_get_user_data(
    uintptr_t address
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::HookEntry *entry =
        memory::find_hook_locked(
            address
        );


    if (!entry) {
        return nullptr;
    }


    return entry->user_data;
}


/* ============================================================
 * Patches
 * ============================================================
 */

bool memory_patch(
    const char *library,
    uintptr_t offset,
    const char *hex_bytes
)
{
    return
        memory_patch_switch(
            library,
            offset,
            hex_bytes,
            true
        );
}


bool memory_patch_switch(
    const char *library,
    uintptr_t offset,
    const char *hex_bytes,
    bool enabled
)
{
    uintptr_t address =
        memory::get_address(
            library,
            offset
        );


    if (!address) {
        return false;
    }


    return
        memory_patch_address(
            address,
            hex_bytes,
            enabled
        );
}


bool memory_restore(
    const char *library,
    uintptr_t offset
)
{
    return
        memory_patch_switch(
            library,
            offset,
            nullptr,
            false
        );
}


bool memory_patch_address(
    uintptr_t address,
    const char *hex_bytes,
    bool enabled
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    return
        memory::set_patch_locked(
            address,
            hex_bytes,
            enabled
        );
}


bool memory_restore_address(
    uintptr_t address
)
{
    return
        memory_patch_address(
            address,
            nullptr,
            false
        );
}


bool memory_is_patched(
    uintptr_t address
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    return
        memory::find_patch_locked(
            address
        ) != nullptr;
}


bool memory_patch_is_enabled(
    uintptr_t address
)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::PatchEntry *entry =
        memory::find_patch_locked(
            address
        );


    if (!entry) {
        return false;
    }


    return entry->applied;
}


/* ============================================================
 * Symbol patches
 * ============================================================
 */

bool memory_patch_symbol(
    const char *library,
    const char *symbol,
    const char *hex_bytes
)
{
    return
        memory_patch_symbol_switch(
            library,
            symbol,
            hex_bytes,
            true
        );
}


bool memory_patch_symbol_switch(
    const char *library,
    const char *symbol,
    const char *hex_bytes,
    bool enabled
)
{
    uintptr_t address =
        memory::resolve_symbol(
            library,
            symbol
        );


    if (!address) {
        return false;
    }


    return
        memory_patch_address(
            address,
            hex_bytes,
            enabled
        );
}


bool memory_restore_symbol(
    const char *library,
    const char *symbol
)
{
    uintptr_t address =
        memory::resolve_symbol(
            library,
            symbol
        );


    if (!address) {
        return false;
    }


    return
        memory_restore_address(
            address
        );
}


/* ============================================================
 * Global cleanup
 * ============================================================
 */

void memory_restore_all_patches(void)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::restore_all_patches_locked();
}


void memory_disable_all_hooks(void)
{
    std::lock_guard<std::mutex> lock(
        memory::g_mutex
    );


    memory::disable_all_hooks_locked();
}


} /* extern "C" */