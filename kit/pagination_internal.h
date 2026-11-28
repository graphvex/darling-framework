#ifndef DARLING_KIT_PAGINATION_INTERNAL_H
#define DARLING_KIT_PAGINATION_INTERNAL_H

/**
 * darling/kit/pagination_internal.h -- internal storage layout for Pagination
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/pagination.h"

#define PAGINATION_MAX_SLOTS    11u
#define PAGINATION_SLOT_TXT_CAP 16u

;;CLASSNAME("PaginationSlotKind")

/**
 * Visual role of a pre-allocated slot button in Pagination.
 *
 * PG_SLOT_HIDDEN   - unused slot
 * PG_SLOT_PREV     - '<' previous-page button
 * PG_SLOT_NEXT     - '>' next-page button
 * PG_SLOT_PAGE     - clickable page number button
 * PG_SLOT_ELLIPSIS - non-clickable '...' gap indicator
 */
typedef enum PaginationSlotKind {
    PG_SLOT_HIDDEN   = 0,
    PG_SLOT_PREV     = 1,
    PG_SLOT_NEXT     = 2,
    PG_SLOT_PAGE     = 3,
    PG_SLOT_ELLIPSIS = 4
} PaginationSlotKind;

/**
 * Fixed slot descriptor for one button/indicator inside Pagination.
 *
 * Pagination *owner      - borrowed owning Pagination
 * Panel *btn             - child button Panel
 * Label *lbl             - owned text Label inside btn
 * PaginationSlotKind kind - role in current layout
 * u32 targetPage         - 1-based page number activated on click
 * bool active            - true when representing current page
 * bool enabled           - false for ellipsis or boundary-disabled arrows
 * utf8 text[]            - NUL-terminated owned button text buffer
 */
typedef struct PaginationSlot {
    Pagination *owner;
    Panel *btn;
    Label *lbl;
    PaginationSlotKind kind;
    u32 targetPage;
    bool active;
    bool enabled;
    utf8 text[PAGINATION_SLOT_TXT_CAP];
} PaginationSlot;

/**
 * Pagination storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded container Panel
 * PaginationSlot slots[]      - fixed pre-allocated button slots
 * u32 totalPages              - total page count (>= 1)
 * u32 currentPage             - active 1-based page index in [1, totalPages]
 * PaginationChangeFn onChangeCb - optional page change callback
 * any onChangeUd              - callback userdata
 */
struct Pagination {
    ContentPanel base;
    PaginationSlot slots[PAGINATION_MAX_SLOTS];
    u32 totalPages;
    u32 currentPage;
    PaginationChangeFn onChangeCb;
    any onChangeUd;
};

#endif
