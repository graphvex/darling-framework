#include "vex.h"
#include "re/type/re_type.h"
#include "nio/darling_memory.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DarlingMemory (graphvex/darling/nio/darling_memory.c)
 * ============================================================================
 * Per-library MemoryArena owner for Darling, backed by Relational Engine's
 * MemoryPool. Starts at zero OS pages and grows on demand until OS OOM.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DarlingMemory (nio/darling_memory)
 * ============================================================================
 * Lazily creates and shuts down Darling's dedicated MemoryArena.
 * ============================================================================
 */

static MemoryArena *s_darlingArena = nullptr;

/** Lazily create and return Darling's page-pooled MemoryArena. */
MemoryArena *Darling_arena() {
    if (s_darlingArena == nullptr)
        s_darlingArena = MemoryArena();
    return s_darlingArena;
}

/** Destroy Darling's MemoryArena and return all pages to MemoryPool. */
fn Darling_arenaShutdown() {
    if (s_darlingArena != nullptr) {
        MemoryArena_destroy(s_darlingArena);
        s_darlingArena = nullptr;
    }
}
