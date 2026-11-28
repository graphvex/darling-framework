#ifndef DARLING_PICKER_COLOR_SWATCH_INTERNAL_H
#define DARLING_PICKER_COLOR_SWATCH_INTERNAL_H

/**
 * darling/picker/color_swatch_internal.h -- internal storage layout for
 * ColorSwatch inheriting Panel at offset 0.
 */

#include "vex.h"
#include "picker/color_swatch.h"
#include "panel/panel_element.h"

/**
 * ColorSwatch storage inheriting Panel at offset 0.
 *
 * Panel base                  - embedded checkerboard backdrop and border Panel
 * Panel *checkerTL            - owned top-left checkerboard tile Panel
 * Panel *checkerTR            - owned top-right checkerboard tile Panel
 * Panel *checkerBL            - owned bottom-left checkerboard tile Panel
 * Panel *checkerBR            - owned bottom-right checkerboard tile Panel
 * Panel *chip                 - owned translucent foreground RGBA chip Panel
 * u32 rgba                    - packed RGBA8 swatch color
 * bool selected               - true when swatch displays active selection ring
 * ColorSwatchClickFn onClickCb - optional click callback
 * any onClickUd               - caller context forwarded to onClickCb
 */
struct ColorSwatch {
    ContentPanel base;
    Panel *checkerTL;
    Panel *checkerTR;
    Panel *checkerBL;
    Panel *checkerBR;
    Panel *chip;
    u32 rgba;
    bool selected;
    ColorSwatchClickFn onClickCb;
    any onClickUd;
};

#endif
