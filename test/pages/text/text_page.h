#ifndef DARLING_TEST_PAGES_TEXT_PAGE_H
#define DARLING_TEST_PAGES_TEXT_PAGE_H

/**
 * darling/test/pages/text/text_page.h -- comprehensive typography showcase:
 * 9px..72px size ramp, multi-font family & bold switcher, drag-resizable
 * wrap-reflow box (WORD/CHAR/NONE), multi-label TextDragEvent highlight scope,
 * underlines, mnemonics, ligatures, and GPU-rotated/warped text cards.
 */

#include "vex.h"
#include "panel/panel.h"
#include "panel/flex_panel.h"
#include "button/button.h"
#include "label/label.h"
#include "app/demo_shell.h"

#define TEXT_FAMILY_COUNT 5u
#define TEXT_SIZE_COUNT   7u

;;CLASSNAME("TextPage")

/**
 * State container for the Text & Typography exhibit.
 *
 * Panel *root                         - scrollable root panel
 * FlexPanel *pageFlow                 - vertical page flow
 * Button *familyBtns[]                - font family selector buttons
 * Button *sizeBtns[]                  - font size ramp buttons (9px..72px)
 * Button *boldBtn                     - bold weight toggle button
 * Button *wrapBtns[3]                 - WORD / CHAR / NONE wrap mode buttons
 * Label *previewLabel                 - live interactive typography preview
 * Label *previewMeta                  - active font/size/weight readout
 * Panel *wrapStage                    - drag-resizable wrap-reflow container
 * Label *wrapLabel                    - reflowing wrapped paragraph Label
 * Label *dragStatus                   - live multi-label TextDragEvent readout
 * u32 familyIndex / sizeIndex / wrapIdx - active switcher indices
 * bool bold                           - active bold toggle
 * utf8 metaBuf[] / statusBuf[]        - formatted status buffers
 */
typedef struct TextPage {
    Panel *root;
    FlexPanel *pageFlow;
    Button *familyBtns[TEXT_FAMILY_COUNT];
    Button *sizeBtns[TEXT_SIZE_COUNT];
    Button *boldBtn;
    Button *wrapBtns[3];
    Label *previewLabel;
    Label *previewMeta;
    Panel *wrapStage;
    Label *wrapLabel;
    Panel *hlCard;
    Label *dragStatus;
    Label *clipStatus;
    u32 familyIndex;
    u32 sizeIndex;
    u32 wrapIdx;
    bool bold;
    utf8 metaBuf[128];
    utf8 statusBuf[128];
    utf8 clipBuf[256];
} TextPage;

TextPage *TextPage_3(const DemoTheme *theme, f32 width, f32 height);
#define TextPage(theme, width, height) TextPage_3((theme), (width), (height))
fn TextPage_destroy(TextPage *page);
Panel *TextPage_panel(const TextPage *page);
fn TextPage_onPaste(TextPage *page, string text);

#endif
