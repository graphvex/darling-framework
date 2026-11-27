#ifndef DARLING_KIT_BREADCRUMB_H
#define DARLING_KIT_BREADCRUMB_H

/**
 * darling/kit/breadcrumb.h -- hierarchical navigation-path Breadcrumb widget
 * inheriting Panel at offset 0 with clickable ancestor items and '/' dividers.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("Breadcrumb")

typedef struct Breadcrumb Breadcrumb;
typedef fn (*BreadcrumbClickFn)(Breadcrumb *bc, u32 index, any userdata);

Breadcrumb *Breadcrumb_0();
Breadcrumb *Breadcrumb_2(f32 width, f32 height);
#define Breadcrumb(...) CONSTRUCTOR_DISPATCH(Breadcrumb, __VA_ARGS__)
fn Breadcrumb_destroy(Breadcrumb *bc);

Panel *Breadcrumb_panel(const Breadcrumb *bc);
i32 Breadcrumb_pushItem(Breadcrumb *bc, string label, BreadcrumbClickFn cb, any ud);
fn Breadcrumb_clear(Breadcrumb *bc);
fn Breadcrumb_popTo(Breadcrumb *bc, u32 index);
u32 Breadcrumb_count(const Breadcrumb *bc);
string Breadcrumb_itemAt(const Breadcrumb *bc, u32 index);

#endif
