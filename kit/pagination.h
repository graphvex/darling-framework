#ifndef DARLING_KIT_PAGINATION_H
#define DARLING_KIT_PAGINATION_H

/**
 * darling/kit/pagination.h -- page-navigation Pagination widget inheriting
 * Panel at offset 0 with previous/next buttons, numbered page buttons, and
 * automatic '...' ellipsis truncation.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Pagination")

typedef struct Pagination Pagination;
typedef fn (*PaginationChangeFn)(Pagination *pg, u32 page, any userdata);

Pagination *Pagination_0();
Pagination *Pagination_3(u32 totalPages, f32 width, f32 height);
#define Pagination(...) CONSTRUCTOR_DISPATCH(Pagination, __VA_ARGS__)
fn Pagination_destroy(Pagination *pg);

Panel *Pagination_panel(const Pagination *pg);
fn Pagination_setPage(Pagination *pg, u32 page);
u32 Pagination_page(const Pagination *pg);
fn Pagination_setTotalPages(Pagination *pg, u32 totalPages);
u32 Pagination_totalPages(const Pagination *pg);
fn Pagination_onChange(Pagination *pg, PaginationChangeFn cb, any userdata);

#endif
