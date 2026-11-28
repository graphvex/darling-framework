#ifndef DARLING_OVERLAY_COMMAND_PALETTE_INTERNAL_H
#define DARLING_OVERLAY_COMMAND_PALETTE_INTERNAL_H

#include "overlay/command_palette.h"
#include "panel/panel_element.h"

/**
 * Single registered command slot inside CommandPalette.
 *
 * CommandPalette *owner       - borrowed parent CommandPalette pointer
 * u32 id                      - caller-assigned command identifier
 * utf8 title[]                - NUL-terminated command title
 * utf8 shortcut[]             - NUL-terminated optional shortcut badge text
 * CommandPaletteActionFn cb   - execution callback
 * any userdata                - caller context pointer
 * Button *rowButton           - owned clickable row Button
 */
typedef struct CommandPaletteSlot {
    CommandPalette *owner;
    u32 id;
    utf8 title[COMMAND_PALETTE_TITLE_CAP];
    utf8 shortcut[COMMAND_PALETTE_SHORTCUT_CAP];
    CommandPaletteActionFn cb;
    any userdata;
    Button *rowButton;
} CommandPaletteSlot;

/**
 * Internal storage for CommandPalette embedding Panel at offset 0.
 *
 * Panel base                      - embedded modal palette Panel at offset 0
 * Panel *searchBox                - owned search input bar Panel
 * Label *promptLabel              - owned '>' search prompt Label
 * Label *queryLabel               - owned query / placeholder Label
 * Label *hintLabel                - owned 'Esc' hint Label
 * Panel *resultsBox               - owned clipped container for filtered rows
 * Label *emptyLabel               - owned 'No matching commands' empty Label
 * CommandPaletteSlot commands[]   - registered command entries
 * u32 commandCount                - total registered commands
 * u32 filteredIndices[]           - indices into commands[] matching query
 * u32 filteredCount               - active filtered match count
 * i32 selectedIndex               - active index inside filteredIndices (-1 if none)
 * f32 scrollOffsetY               - vertical scroll offset inside resultsBox
 * f32 width                       - configured palette width
 * f32 height                      - configured palette height
 * utf8 query[]                    - NUL-terminated active query string
 * Frame *hostFrame                - borrowed Frame while open
 * Panel *previousFocus            - borrowed Panel focused prior to opening
 * bool open                       - true while mounted in OverlayRoot
 * bool closing                    - re-entrancy guard during close
 */
struct CommandPalette {
    ContentPanel base;
    Panel *searchBox;
    Label *promptLabel;
    Label *queryLabel;
    Label *hintLabel;
    Panel *resultsBox;
    Label *emptyLabel;
    CommandPaletteSlot commands[COMMAND_PALETTE_MAX_COMMANDS];
    u32 commandCount;
    u32 filteredIndices[COMMAND_PALETTE_MAX_COMMANDS];
    u32 filteredCount;
    i32 selectedIndex;
    f32 scrollOffsetY;
    f32 width;
    f32 height;
    utf8 query[COMMAND_PALETTE_QUERY_CAP];
    Frame *hostFrame;
    Panel *previousFocus;
    bool open;
    bool closing;
};

#endif
