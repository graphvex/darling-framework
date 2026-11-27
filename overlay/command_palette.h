#ifndef DARLING_OVERLAY_COMMAND_PALETTE_H
#define DARLING_OVERLAY_COMMAND_PALETTE_H

/**
 * darling/overlay/command_palette.h -- centered modal Cmd+K CommandPalette.
 *
 * Embeds Panel at offset 0 and mounts centered onto Frame_overlay(frame) with
 * modal scrim, live query filtering via Panel_setOnChar / CommandPalette_setQuery,
 * keyboard Up/Down/Enter/Backspace/Esc navigation, and clickable command rows.
 */

#include "vex.h"
#include "panel/panel.h"
#include "frame/frame.h"

#define COMMAND_PALETTE_MAX_COMMANDS   64u
#define COMMAND_PALETTE_TITLE_CAP      128u
#define COMMAND_PALETTE_SHORTCUT_CAP   32u
#define COMMAND_PALETTE_QUERY_CAP      128u
#define COMMAND_PALETTE_DEFAULT_WIDTH  520.0f
#define COMMAND_PALETTE_DEFAULT_HEIGHT 360.0f

;;CLASSNAME("CommandPalette")

typedef struct CommandPalette CommandPalette;

typedef fn (*CommandPaletteActionFn)(CommandPalette *palette, u32 commandId, any userdata);

/**
 * Allocates a CommandPalette with default dimensions (520.0f x 360.0f).
 * @return newly allocated CommandPalette, or nullptr on allocation failure
 */
CommandPalette *CommandPalette_0();

/**
 * Allocates a CommandPalette with explicit width and height.
 * @param width  palette width in Frame units
 * @param height palette height in Frame units
 * @return newly allocated CommandPalette, or nullptr on allocation failure
 */
CommandPalette *CommandPalette_2(f32 width, f32 height);

#define CommandPalette(...) CONSTRUCTOR_DISPATCH(CommandPalette, __VA_ARGS__)

/**
 * Closes the CommandPalette if open and destroys its Panel tree.
 * @param cp command palette instance to destroy
 */
fn CommandPalette_destroy(CommandPalette *cp);

/**
 * Returns the embedded base Panel pointer for this CommandPalette.
 * @param cp command palette instance
 * @return base Panel pointer, or nullptr if cp is nullptr
 */
;;GETTER
Panel *CommandPalette_panel(const CommandPalette *cp);

/**
 * Registers a command entry in the palette (up to 64 entries).
 * @param cp       command palette instance
 * @param id       caller-assigned command identifier
 * @param title    display title text
 * @param shortcut optional shortcut label (may be nullptr)
 * @param cb       action callback invoked when executed
 * @param userdata caller context pointer passed to cb
 * @return true on success, false on invalid arguments or full capacity
 */
bool CommandPalette_addCommand(CommandPalette *cp, u32 id, string title,
                               string shortcut, CommandPaletteActionFn cb, any userdata);

/**
 * Removes all registered commands from the palette.
 * @param cp command palette instance
 */
fn CommandPalette_clearCommands(CommandPalette *cp);

/**
 * Returns total registered command count.
 * @param cp command palette instance
 * @return command count
 */
u32 CommandPalette_commandCount(const CommandPalette *cp);

/**
 * Updates the active search filter query and refreshes visible matching rows.
 * @param cp    command palette instance
 * @param query filter text (nullptr clears query)
 */
fn CommandPalette_setQuery(CommandPalette *cp, string query);

/**
 * Returns the current search filter query string.
 * @param cp command palette instance
 * @return NUL-terminated query string
 */
string CommandPalette_query(const CommandPalette *cp);

/**
 * Returns the number of commands currently matching the search query.
 * @param cp command palette instance
 * @return filtered command count
 */
u32 CommandPalette_filteredCount(const CommandPalette *cp);

/**
 * Returns the active highlight index within filtered results (-1 if empty).
 * @param cp command palette instance
 * @return zero-based filtered index, or -1 if no match
 */
i32 CommandPalette_selectedIndex(const CommandPalette *cp);

/**
 * Sets the active highlight index within filtered results.
 * @param cp    command palette instance
 * @param index zero-based filtered index
 */
fn CommandPalette_setSelectedIndex(CommandPalette *cp, i32 index);

/**
 * Opens the CommandPalette centered inside Frame_overlay(frame) and focuses it.
 * @param cp    command palette instance
 * @param frame target Frame owning OverlayRoot
 */
fn CommandPalette_open(CommandPalette *cp, Frame *frame);

/**
 * Closes the CommandPalette and restores prior keyboard focus.
 * @param cp command palette instance
 */
fn CommandPalette_close(CommandPalette *cp);

/**
 * Queries whether the CommandPalette is currently open.
 * @param cp command palette instance
 * @return true while open, false otherwise
 */
bool CommandPalette_isOpen(const CommandPalette *cp);

#endif
