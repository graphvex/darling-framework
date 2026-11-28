#ifndef DARLING_KIT_BREADCRUMB_INTERNAL_H
#define DARLING_KIT_BREADCRUMB_INTERNAL_H

/**
 * darling/kit/breadcrumb_internal.h -- internal storage layout for Breadcrumb
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel_element.h"
#include "kit/breadcrumb.h"

#define BREADCRUMB_TEXT_CAP 128u

/**
 * Single segment entry in a Breadcrumb trail.
 *
 * Breadcrumb *owner    - borrowed owning Breadcrumb
 * u32 index            - 0-based trail item index
 * utf8 text[]          - NUL-terminated owned item label text
 * BreadcrumbClickFn cb - click callback invoked for ancestor clicks
 * any ud               - caller userdata forwarded to cb
 */
typedef struct BreadcrumbItem {
    Breadcrumb *owner;
    u32 index;
    utf8 text[BREADCRUMB_TEXT_CAP];
    BreadcrumbClickFn cb;
    any ud;
} BreadcrumbItem;

/**
 * Breadcrumb storage inheriting Panel at offset 0.
 *
 * Panel base            - embedded trail container Panel
 * BreadcrumbItem *items - arena-owned growable item array
 * u32 count             - active item count
 * u32 capacity          - allocated item capacity
 * f32 lastLayoutH       - height used for last trail rebuild
 * bool dirty            - true when trail items changed and need rebuild
 */
struct Breadcrumb {
    ContentPanel base;
    BreadcrumbItem *items;
    u32 count;
    u32 capacity;
    f32 lastLayoutH;
    bool dirty;
};

#endif
