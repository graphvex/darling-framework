#include "vex.h"
#include "pages/text/text_page.h"
#include "bridge/clipboard.h"
#include "nio/darling_memory.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TextPage
 * ============================================================================
 * Comprehensive typography showcase exercising CoreText R8 chained glyph
 * atlases across 5 font families, 9px..72px display sizes, drag-resizable
 * wrap-reflow (WORD/CHAR/NONE), multi-label TextDragEvent highlighting,
 * underlines, mnemonics, ligatures, and GPU-rotated text cards.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: TextPage (test/pages/text/text_page.c)
 * ============================================================================
 * Scrollable column hosting Live Font Playground, Drag-Resizable Wrap Reflow
 * Box, Multi-Label Text Highlight Scope, Decorations + Mnemonics + Ligatures,
 * and Rotated/Warped Text Showcase.
 *
 * --CONSTRUCTORS-------------------------
 * public   TextPage_3(...)         builds the Text & Typography exhibit
 *
 * --FUNCTIONS----------------------------
 * public   TextPage_destroy(...)   frees page wrapper and unmounted root
 * public   TextPage_panel(...)     returns root Panel  ============================================================================
 */

static string kTextFamilies[TEXT_FAMILY_COUNT] = {
    "Helvetica Neue",
    "Avenir Next",
    "Menlo",
    "Georgia",
    "Comic Sans MS"
};

static const f32 kTextSizes[TEXT_SIZE_COUNT] = {
    9.0f, 12.0f, 16.0f, 22.0f, 32.0f, 48.0f, 72.0f
};

static string kTextSizeLabels[TEXT_SIZE_COUNT] = {
    "9px", "12px", "16px", "22px", "32px", "48px", "72px"
};

;;GETTER
static Panel textGetRoot(const TextPage *p)
{
    return p ? (*p).root : Panel_zero();
}
;;SETTER
static fn TextPage_setRoot(TextPage *p, Panel root)
{
    if (p)
        (*p).root = root;
}
;;SETTER
static fn TextPage_setFlow(TextPage *p, FlexPanel f)
{
    if (p)
        (*p).pageFlow = f;
}
;;GETTER
static Button textGetFamilyBtn(const TextPage *p, u32 i)
{
    return (p && i < TEXT_FAMILY_COUNT) ? (*p).familyBtns[i] : Button_zero();
}
;;SETTER
static fn TextPage_setFamilyBtn(TextPage *p, u32 i, Button b)
{
    if (p && i < TEXT_FAMILY_COUNT)
        (*p).familyBtns[i] = b;
}
;;GETTER
static Button textGetSizeBtn(const TextPage *p, u32 i)
{
    return (p && i < TEXT_SIZE_COUNT) ? (*p).sizeBtns[i] : Button_zero();
}
;;SETTER
static fn TextPage_setSizeBtn(TextPage *p, u32 i, Button b)
{
    if (p && i < TEXT_SIZE_COUNT)
        (*p).sizeBtns[i] = b;
}
;;GETTER
static Button textGetBoldBtn(const TextPage *p)
{
    return p ? (*p).boldBtn : Button_zero();
}
;;SETTER
static fn TextPage_setBoldBtn(TextPage *p, Button b)
{
    if (p)
        (*p).boldBtn = b;
}
;;GETTER
static Button textGetWrapBtn(const TextPage *p, u32 i)
{
    return (p && i < 3u) ? (*p).wrapBtns[i] : Button_zero();
}
;;SETTER
static fn TextPage_setWrapBtn(TextPage *p, u32 i, Button b)
{
    if (p && i < 3u)
        (*p).wrapBtns[i] = b;
}
;;GETTER
static Label textGetPreview(const TextPage *p)
{
    return p ? (*p).previewLabel : Label_zero();
}
;;SETTER
static fn TextPage_setPreview(TextPage *p, Label l)
{
    if (p)
        (*p).previewLabel = l;
}
;;GETTER
static Label textGetMeta(const TextPage *p)
{
    return p ? (*p).previewMeta : Label_zero();
}
;;SETTER
static fn TextPage_setMeta(TextPage *p, Label l)
{
    if (p)
        (*p).previewMeta = l;
}
;;SETTER
static fn TextPage_setWrapStage(TextPage *p, Panel s)
{
    if (p)
        (*p).wrapStage = s;
}
;;GETTER
static Label textGetWrapLabel(const TextPage *p)
{
    return p ? (*p).wrapLabel : Label_zero();
}
;;SETTER
static fn TextPage_setWrapLabel(TextPage *p, Label l)
{
    if (p)
        (*p).wrapLabel = l;
}
;;GETTER
static Label textGetDragStatus(const TextPage *p)
{
    return p ? (*p).dragStatus : Label_zero();
}
;;SETTER
static fn TextPage_setDragStatus(TextPage *p, Label l)
{
    if (p)
        (*p).dragStatus = l;
}
;;GETTER
static u32 textGetFamilyIdx(const TextPage *p)
{
    return p ? (*p).familyIndex : 0u;
}
;;SETTER
static fn TextPage_setFamilyIdx(TextPage *p, u32 i)
{
    if (p && i < TEXT_FAMILY_COUNT)
        (*p).familyIndex = i;
}
;;GETTER
static u32 textGetSizeIdx(const TextPage *p)
{
    return p ? (*p).sizeIndex : 0u;
}
;;SETTER
static fn TextPage_setSizeIdx(TextPage *p, u32 i)
{
    if (p && i < TEXT_SIZE_COUNT)
        (*p).sizeIndex = i;
}
;;GETTER
static u32 textGetWrapIdx(const TextPage *p)
{
    return p ? (*p).wrapIdx : 0u;
}
;;SETTER
static fn TextPage_setWrapIdx(TextPage *p, u32 i)
{
    if (p && i < 3u)
        (*p).wrapIdx = i;
}
;;GETTER
static bool textGetBold(const TextPage *p)
{
    return p ? (*p).bold : false;
}
;;SETTER
static fn TextPage_setBold(TextPage *p, bool b)
{
    if (p)
        (*p).bold = b;
}
;;GETTER
static utf8 *textGetMetaBuf(TextPage *p)
{
    return p ? (*p).metaBuf : nullptr;
}
;;GETTER
static utf8 *textGetStatusBuf(TextPage *p)
{
    return p ? (*p).statusBuf : nullptr;
}
;;GETTER
static bool dragEvIsDragging(const TextDragEvent *ev)
{
    return ev ? (*ev).dragging : false;
}
;;GETTER
static u32 dragEvLabels(const TextDragEvent *ev)
{
    return ev ? (*ev).selectedLabels : 0u;
}
;;GETTER
static i32 dragEvAnchor(const TextDragEvent *ev)
{
    return ev ? (*ev).anchorIndex : 0;
}
;;GETTER
static i32 dragEvFocus(const TextDragEvent *ev)
{
    return ev ? (*ev).focusIndex : 0;
}

static fn textSyncPreview(TextPage *page)
{
    if (!page)
        return;

    u32 fi = textGetFamilyIdx(page);
    u32 si = textGetSizeIdx(page);
    bool bold = textGetBold(page);
    for (u32 i = 0u; i < TEXT_FAMILY_COUNT; i++)
        Button_setActive(textGetFamilyBtn(page, i), i == fi);
    for (u32 i = 0u; i < TEXT_SIZE_COUNT; i++)
        Button_setActive(textGetSizeBtn(page, i), i == si);
    Button_setActive(textGetBoldBtn(page), bold);

    Label prev = textGetPreview(page);
    if (prev.pointer)
        Label_setFont(prev, kTextFamilies[fi], kTextSizes[si], bold);

    Label meta = textGetMeta(page);
    utf8 *buf = textGetMetaBuf(page);
    if (meta.pointer && buf) {
        snprintf(buf, 128u, "Active: %s | %.0fpx | %s (512x512 chained CoreText R8 shelf atlas)",
                 kTextFamilies[fi], (d64) kTextSizes[si], bold ? "Bold" : "Regular");
        Label_setText(meta, buf);
    }
}

static fn textSyncWrap(TextPage *page)
{
    if (!page)
        return;

    u32 wi = textGetWrapIdx(page);
    for (u32 i = 0u; i < 3u; i++)
        Button_setActive(textGetWrapBtn(page, i), i == wi);

    Label wl = textGetWrapLabel(page);
    if (wl.pointer) {
        LabelWrap mode = wi == 0u ? LABEL_WRAP_WORD : (wi == 1u ? LABEL_WRAP_CHAR : LABEL_WRAP_NONE);
        Label_setWrap(wl, mode);
    }
}

static fn onWrapStageLayout([[maybe_unused]] Panel box, Rect r, any ud)
{
    TextPage *page = (TextPage*) ud;
    Label wl = textGetWrapLabel(page);
    if (wl.pointer) {
        f32 mw = r.width - 36.0f;
        if (mw < 80.0f)
            mw = 80.0f;
        Label_setMaxWidth(wl, mw);
    }
}

static fn onFamilyClick(Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    for (u32 i = 0u; i < TEXT_FAMILY_COUNT; i++) {
        if (textGetFamilyBtn(page, i).pointer == btn.pointer) {
            TextPage_setFamilyIdx(page, i);
            textSyncPreview(page);
            return;
        }
    }
}

static fn onSizeClick(Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    for (u32 i = 0u; i < TEXT_SIZE_COUNT; i++) {
        if (textGetSizeBtn(page, i).pointer == btn.pointer) {
            TextPage_setSizeIdx(page, i);
            textSyncPreview(page);
            return;
        }
    }
}

static fn onBoldClick([[maybe_unused]] Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    TextPage_setBold(page, !textGetBold(page));
    textSyncPreview(page);
}

static fn onWrapClick(Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    for (u32 i = 0u; i < 3u; i++) {
        if (textGetWrapBtn(page, i).pointer == btn.pointer) {
            TextPage_setWrapIdx(page, i);
            textSyncWrap(page);
            return;
        }
    }
}

static fn onTextScopeDrag([[maybe_unused]] Panel p, const TextDragEvent *ev, any ud)
{
    TextPage *page = (TextPage*) ud;
    Label st = textGetDragStatus(page);
    utf8 *buf = textGetStatusBuf(page);
    if (!st.pointer || !buf || !ev)
        return;

    snprintf(buf, 128u, "Selection: %s | labels=%u | span=[%d..%d] (double-click word, triple-click line)",
             dragEvIsDragging(ev) ? "dragging" : "released",
             dragEvLabels(ev), dragEvAnchor(ev), dragEvFocus(ev));
    Label_setText(st, buf);
}

;;GETTER
static Panel textGetHlCard(const TextPage *p)
{
    return p ? (*p).hlCard : Panel_zero();
}
;;SETTER
static fn TextPage_setHlCard(TextPage *p, Panel c)
{
    if (p)
        (*p).hlCard = c;
}
;;GETTER
static Label textGetClipStatus(const TextPage *p)
{
    return p ? (*p).clipStatus : Label_zero();
}
;;SETTER
static fn TextPage_setClipStatus(TextPage *p, Label l)
{
    if (p)
        (*p).clipStatus = l;
}
;;GETTER
static utf8 *textGetClipBuf(TextPage *p)
{
    return p ? (*p).clipBuf : nullptr;
}

static fn onClipCopySelection([[maybe_unused]] Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    Panel hl = textGetHlCard(page);
    Label cs = textGetClipStatus(page);
    utf8 *buf = textGetClipBuf(page);
    if (!hl.pointer || !cs.pointer || !buf)
        return;

    bool ok = DarlingClipboard_copyPanelSelection(hl);
    snprintf(buf, 256u,
             ok ? "Clipboard: copied active selection to OS pasteboard (Cmd/Ctrl+C also works)."
                : "Clipboard: no selection in scope -- drag text or click Select All first.");
    Label_setText(cs, (string) buf);
}

static fn onClipSelectAll([[maybe_unused]] Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    Panel hl = textGetHlCard(page);
    Label cs = textGetClipStatus(page);
    utf8 *buf = textGetClipBuf(page);
    if (!hl.pointer || !cs.pointer || !buf)
        return;

    (discard) DarlingClipboard_selectAllInPanel(hl);
    snprintf(buf, 256u,
             "Clipboard: selected all highlightable labels in scope (Cmd/Ctrl+A).");
    Label_setText(cs, (string) buf);
}

static fn onClipCopySample([[maybe_unused]] Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    Label cs = textGetClipStatus(page);
    utf8 *buf = textGetClipBuf(page);
    if (!cs.pointer || !buf)
        return;

    bool ok = DarlingClipboard_setText("Darling + Graphvex GPU Typography Sample");
    snprintf(buf, 256u,
             ok ? "Clipboard: wrote sample string to OS pasteboard."
                : "Clipboard: failed to write OS pasteboard.");
    Label_setText(cs, (string) buf);
}

static fn onClipPaste([[maybe_unused]] Button btn, any ud)
{
    TextPage *page = (TextPage*) ud;
    Label cs = textGetClipStatus(page);
    utf8 *buf = textGetClipBuf(page);
    if (!cs.pointer || !buf)
        return;

    utf8 tmp[180];
    bytes len = DarlingClipboard_getText(tmp, sizeof(tmp));
    if (len > 0u) {
        snprintf(buf, 256u, "Pasted (%lluB): %s", (u64) len, (string) tmp);
    } else {
        snprintf(buf, 256u, "Clipboard: pasteboard has no text.");
    }
    Label_setText(cs, (string) buf);
}

fn TextPage_onPaste(TextPage *page, string text)
{
    Label cs = textGetClipStatus(page);
    utf8 *buf = textGetClipBuf(page);
    if (!cs.pointer || !buf || !text)
        return;

    snprintf(buf, 256u, "Cmd/Ctrl+V Paste: %.180s", text);
    Label_setText(cs, (string) buf);
}

;;CONSTRUCTOR
TextPage *TextPage_3(const DemoTheme *theme, f32 width, f32 height)
{
    if (!theme)
        return nullptr;

    TextPage *page = (TextPage*) MemoryArena_alloc(Darling_arena(), 0, sizeof(TextPage));
    if (!page)
        return nullptr;

    memset(page, 0, sizeof(TextPage));
    TextPage_setFamilyIdx(page, 0u);
    TextPage_setSizeIdx(page, 4u);
    TextPage_setWrapIdx(page, 0u);

    f32 pageH = height > 1520.0f ? height : 1520.0f;
    Panel root = Panel(width, pageH);
    FlexPanel flow = FlexPanel(FLEX_COLUMN, width, pageH);
    if (!root.pointer || !flow.pointer) {
        Panel_destroy(&root);
        FlexPanel_destroy(&flow);
        MemoryArena_free(Darling_arena(), page);
        return nullptr;
    }

    Panel_setRadius(root, 0.0f);
    Panel_setBackground(root, ColorRGBA_pack(14u, 19u, 30u, 255u));
    Panel_setTag(root, "page_text");
    TextPage_setRoot(page, root);
    TextPage_setFlow(page, flow);

    Panel_setRadius(flow, 0.0f);
    Panel_setBackground(flow, ColorRGBA_pack(0u, 0u, 0u, 0u));
    Panel_setFillParent(flow, true);
    FlexPanel_setPadding(flow, 24.0f, 20.0f);
    FlexPanel_setGap(flow, 18.0f);
    FlexPanel_setAlign(flow, FLEX_STRETCH);
    Panel_add(root, flow);

    f32 innerW = width - 48.0f;

    Panel hdr = Panel(innerW, 70.0f);
    if (hdr.pointer) {
        Panel_setBackground(hdr, ColorRGBA_pack(0u, 0u, 0u, 0u));
        Label t = Label("Text -- 9px..72px Fonts, Reflow Wrap, Highlighting, Mnemonics & Warped Text",
                         ColorRGBA_pack(240u, 246u, 255u, 255u));
        Label s = Label("Live CoreText shaping + 512x512 chained GPU glyph atlas with rotation, ligatures, and drag-selection",
                         ColorRGBA_pack(146u, 174u, 214u, 255u));
        if (t.pointer) {
            Label_setFont(t, "Helvetica Neue", 28.0f, true);
            Label_setOffset(t, 0.0f, 0.0f);
            Panel_addLabel(hdr, t);
        }
        if (s.pointer) {
            Label_setFont(s, "Helvetica Neue", 15.0f, false);
            Label_setOffset(s, 0.0f, 40.0f);
            Panel_addLabel(hdr, s);
        }
        FlexPanel_add(flow, hdr);
    }

    Panel playground = Panel(innerW, 258.0f);
    if (playground.pointer) {
        Panel_setRadius(playground, 6.0f);
        Panel_setBackground(playground, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(playground, ColorRGBA_pack(96u, 165u, 250u, 255u), 1.5f);

        FlexPanel famRow = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (famRow.pointer) {
            Panel_setLocation(famRow, 16.0f, 14.0f);
            Panel_setBackground(famRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(famRow, 8.0f);
            for (u32 i = 0u; i < TEXT_FAMILY_COUNT; i++) {
                Button b = Button(kTextFamilies[i], SIZE_AUTO, 34.0f);
                if (!b.pointer)
                    continue;
                Button_setFont(b, "Helvetica Neue", 13.0f, true);
                Button_onClick(b, onFamilyClick, page);
                TextPage_setFamilyBtn(page, i, b);
                FlexPanel_add(famRow, b);
            }
            Panel_add(playground, famRow);
        }

        FlexPanel sizeRow = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (sizeRow.pointer) {
            Panel_setLocation(sizeRow, 16.0f, 58.0f);
            Panel_setBackground(sizeRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(sizeRow, 8.0f);
            for (u32 i = 0u; i < TEXT_SIZE_COUNT; i++) {
                Button b = Button(kTextSizeLabels[i], SIZE_AUTO, 32.0f);
                if (!b.pointer)
                    continue;
                Button_setFont(b, "Menlo", 12.0f, true);
                Button_onClick(b, onSizeClick, page);
                TextPage_setSizeBtn(page, i, b);
                FlexPanel_add(sizeRow, b);
            }
            Button bb = Button("Bold", SIZE_AUTO, 32.0f);
            if (bb.pointer) {
                Button_setFont(bb, "Helvetica Neue", 13.0f, true);
                Button_onClick(bb, onBoldClick, page);
                TextPage_setBoldBtn(page, bb);
                FlexPanel_add(sizeRow, bb);
            }
            Panel_add(playground, sizeRow);
        }

        Label meta = Label("", ColorRGBA_pack(94u, 234u, 212u, 255u));
        Label prev = Label("The quick brown fox jumps over 1280x760 lazy glyphs!",
                            ColorRGBA_pack(244u, 248u, 255u, 255u));
        if (meta.pointer) {
            Label_setFont(meta, "Menlo", 12.0f, false);
            Label_setOffset(meta, 18.0f, 102.0f);
            Panel_addLabel(playground, meta);
            TextPage_setMeta(page, meta);
        }
        if (prev.pointer) {
            Label_setOffset(prev, 18.0f, 132.0f);
            Label_setHighlightable(prev, true);
            Panel_addLabel(playground, prev);
            TextPage_setPreview(page, prev);
        }
        FlexPanel_add(flow, playground);
    }

    Panel wrapCard = Panel(innerW, 270.0f);
    if (wrapCard.pointer) {
        Panel_setRadius(wrapCard, 6.0f);
        Panel_setBackground(wrapCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(wrapCard, ColorRGBA_pack(52u, 211u, 153u, 220u), 1.5f);

        FlexPanel wrow = FlexPanel(FLEX_ROW, innerW - 32.0f, 38.0f);
        if (wrow.pointer) {
            Panel_setLocation(wrow, 16.0f, 14.0f);
            Panel_setBackground(wrow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(wrow, 8.0f);
            static string wNames[3] = { "WRAP_WORD", "WRAP_CHAR", "WRAP_NONE" };
            for (u32 i = 0u; i < 3u; i++) {
                Button b = Button(wNames[i], SIZE_AUTO, 32.0f);
                if (!b.pointer)
                    continue;
                Button_setFont(b, "Menlo", 12.0f, true);
                Button_onClick(b, onWrapClick, page);
                TextPage_setWrapBtn(page, i, b);
                FlexPanel_add(wrow, b);
            }
            Panel_add(wrapCard, wrow);
        }

        Panel wStage = Panel(460.0f, 186.0f);
        if (wStage.pointer) {
            Panel_setLocation(wStage, 18.0f, 64.0f);
            Panel_setMinSize(wStage, 180.0f, 110.0f);
            Panel_setMaxSize(wStage, 920.0f, 196.0f);
            Panel_setResizable(wStage, true);
            Panel_setRadius(wStage, 5.0f);
            Panel_setBackground(wStage, ColorRGBA_pack(11u, 15u, 24u, 255u));
            Panel_setBorder(wStage, 0x34D399FFu, 1.5f);
            Panel_setOnLayout(wStage, onWrapStageLayout, page);
            TextPage_setWrapStage(page, wStage);

            Label wl = Label(
                "Drag the bottom-right corner of this box to watch live line-wrapping reflow in real time! Switch between WORD, CHAR, and NONE modes above.",
                ColorRGBA_pack(226u, 238u, 255u, 255u));
            if (wl.pointer) {
                Label_setFont(wl, "Helvetica Neue", 18.0f, false);
                Label_setWrap(wl, LABEL_WRAP_WORD);
                Label_setMaxWidth(wl, 424.0f);
                Label_setHighlightable(wl, true);
                Label_setOffset(wl, 16.0f, 16.0f);
                Panel_addLabel(wStage, wl);
                TextPage_setWrapLabel(page, wl);
            }
            Panel_add(wrapCard, wStage);
        }
        FlexPanel_add(flow, wrapCard);
    }

    Panel hlCard = Panel(innerW, 336.0f);
    if (hlCard.pointer) {
        TextPage_setHlCard(page, hlCard);
        Panel_setRadius(hlCard, 6.0f);
        Panel_setBackground(hlCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(hlCard, 0xFBBF24FFu, 1.5f);
        Panel_onTextDrag(hlCard, onTextScopeDrag, page);

        Label l0 = Label("9px micro caption -- balanced 24px vertical grab hitbox makes tiny text effortless to select.",
                          ColorRGBA_pack(146u, 174u, 214u, 255u));
        Label l1 = Label("Drag across all three labels inside this scope card, double-click any word, or triple-click a line!",
                          ColorRGBA_pack(236u, 243u, 255u, 255u));
        Label l2 = Label("32px Selectable Headline", ColorRGBA_pack(250u, 204u, 21u, 255u));
        Label st = Label("Selection: idle (drag anywhere inside this yellow-bordered scope card)",
                          ColorRGBA_pack(52u, 211u, 153u, 255u));
        if (l0.pointer) {
            Label_setFont(l0, "Helvetica Neue", 9.0f, false);
            Label_setHighlightable(l0, true);
            Label_setOffset(l0, 20.0f, 20.0f);
            Panel_addLabel(hlCard, l0);
        }
        if (l1.pointer) {
            Label_setFont(l1, "Georgia", 20.0f, false);
            Label_setHighlightable(l1, true);
            Label_setWrap(l1, LABEL_WRAP_WORD);
            Label_setMaxWidth(l1, innerW - 44.0f);
            Label_setOffset(l1, 20.0f, 52.0f);
            Panel_addLabel(hlCard, l1);
        }
        if (l2.pointer) {
            Label_setFont(l2, "Avenir Next", 32.0f, true);
            Label_setHighlightable(l2, true);
            Label_setOffset(l2, 20.0f, 132.0f);
            Panel_addLabel(hlCard, l2);
        }
        if (st.pointer) {
            Label_setFont(st, "Menlo", 12.0f, false);
            Label_setOffset(st, 20.0f, 204.0f);
            Panel_addLabel(hlCard, st);
            TextPage_setDragStatus(page, st);
        }

        FlexPanel clipRow = FlexPanel(FLEX_ROW, innerW - 40.0f, 36.0f);
        if (clipRow.pointer) {
            Panel_setLocation(clipRow, 20.0f, 240.0f);
            Panel_setBackground(clipRow, ColorRGBA_pack(0u, 0u, 0u, 0u));
            FlexPanel_setGap(clipRow, 10.0f);
            Button cb1 = Button("Copy Selection", 140.0f, 32.0f);
            Button cb2 = Button("Select All", 110.0f, 32.0f);
            Button cb3 = Button("Copy Sample", 130.0f, 32.0f);
            Button cb4 = Button("Paste Clipboard", 150.0f, 32.0f);
            if (cb1.pointer) {
                Button_setFont(cb1, "Helvetica Neue", 13.0f, true);
                Button_onClick(cb1, onClipCopySelection, page);
                FlexPanel_add(clipRow, cb1);
            }
            if (cb2.pointer) {
                Button_setFont(cb2, "Helvetica Neue", 13.0f, false);
                Button_onClick(cb2, onClipSelectAll, page);
                FlexPanel_add(clipRow, cb2);
            }
            if (cb3.pointer) {
                Button_setFont(cb3, "Helvetica Neue", 13.0f, false);
                Button_onClick(cb3, onClipCopySample, page);
                FlexPanel_add(clipRow, cb3);
            }
            if (cb4.pointer) {
                Button_setFont(cb4, "Helvetica Neue", 13.0f, true);
                Button_onClick(cb4, onClipPaste, page);
                FlexPanel_add(clipRow, cb4);
            }
            Panel_add(hlCard, clipRow);
        }

        Label cs = Label("Clipboard: ready (Cmd/Ctrl+A, Cmd/Ctrl+C, Cmd/Ctrl+V enabled)",
                          ColorRGBA_pack(147u, 197u, 253u, 255u));
        if (cs.pointer) {
            Label_setFont(cs, "Menlo", 12.0f, false);
            Label_setOffset(cs, 20.0f, 294.0f);
            Panel_addLabel(hlCard, cs);
            TextPage_setClipStatus(page, cs);
        }
        FlexPanel_add(flow, hlCard);
    }

    Panel decoCard = Panel(innerW, 204.0f);
    if (decoCard.pointer) {
        Panel_setRadius(decoCard, 6.0f);
        Panel_setBackground(decoCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(decoCard, 0xA78BFAFFu, 1.5f);

        Label u1 = Label("Underlined Link Typography (Label_setUnderline)", ColorRGBA_pack(56u, 189u, 248u, 255u));
        Label m1 = Label("File    Edit    View    Window (Mnemonics F / E / V / W)", ColorRGBA_pack(52u, 211u, 153u, 255u));
        Label lig = Label("CoreText Ligatures: fi fl ffi ffl == != <= >= ::", ColorRGBA_pack(244u, 240u, 255u, 255u));
        if (u1.pointer) {
            Label_setFont(u1, "Helvetica Neue", 20.0f, true);
            Label_setUnderline(u1, true);
            Label_setOffset(u1, 20.0f, 20.0f);
            Panel_addLabel(decoCard, u1);
        }
        if (m1.pointer) {
            Label_setFont(m1, "Helvetica Neue", 20.0f, false);
            Label_setMnemonic(m1, 'F');
            Label_setOffset(m1, 20.0f, 76.0f);
            Panel_addLabel(decoCard, m1);
        }
        if (lig.pointer) {
            Label_setFont(lig, "Menlo", 20.0f, false);
            Label_setLigatures(lig, true);
            Label_setOffset(lig, 20.0f, 134.0f);
            Panel_addLabel(decoCard, lig);
        }
        FlexPanel_add(flow, decoCard);
    }

    Panel warpCard = Panel(innerW, 236.0f);
    if (warpCard.pointer) {
        Panel_setRadius(warpCard, 6.0f);
        Panel_setBackground(warpCard, ColorRGBA_pack(19u, 26u, 42u, 255u));
        Panel_setBorder(warpCard, 0xF472B6FFu, 1.5f);

        Label wt = Label("Rotated / Warped GPU Glyph Quads (collage_text.metal vertex rotation around pivot)",
                          ColorRGBA_pack(244u, 114u, 182u, 255u));
        if (wt.pointer) {
            Label_setFont(wt, "Menlo", 13.0f, true);
            Label_setOffset(wt, 18.0f, 14.0f);
            Panel_addLabel(warpCard, wt);
        }

        static string wTexts[3] = { "TILTED -14 DEG", "WARPED +8 DEG", "STEEPLY +22 DEG" };
        static const f32 wAngles[3] = { -14.0f, 8.0f, 22.0f };
        static const u32 wCols[3] = { 0x38BDF8FFu, 0x34D399FFu, 0xF472B6FFu };
        for (u32 i = 0u; i < 3u; i++) {
            Panel rc = Panel(236.0f, 82.0f);
            if (!rc.pointer)
                continue;
            Panel_setLocation(rc, 48.0f + (f32) i * 296.0f, 84.0f);
            Panel_setPivot(rc, PART_CENTER);
            Panel_setRotation(rc, wAngles[i]);
            Panel_setRadius(rc, 6.0f);
            Panel_setBackground(rc, ColorRGBA_pack(28u, 38u, 64u, 255u));
            Panel_setBorder(rc, wCols[i], 2.0f);
            Panel_setShadow(rc, 0.0f, 8.0f, 18.0f, ColorRGBA_pack(0u, 0u, 0u, 140u));
            Label wl = Label(wTexts[i], wCols[i]);
            if (wl.pointer) {
                Label_setFont(wl, "Helvetica Neue", 20.0f, true);
                Label_setOffset(wl, 28.0f, 26.0f);
                Panel_addLabel(rc, wl);
            }
            Panel_add(warpCard, rc);
        }
        FlexPanel_add(flow, warpCard);
    }

    textSyncPreview(page);
    textSyncWrap(page);
    return page;
}

;;DECONSTRUCT
fn TextPage_destroy(TextPage *page)
{
    if (!page)
        return;

    Panel root = textGetRoot(page);
    if (root.pointer && !Panel_parent(root).pointer && !Panel_isOwnedByFrame(root))
        Panel_destroy(&root);

    MemoryArena_free(Darling_arena(), page);
}

Panel TextPage_panel(const TextPage *page)
{
    return textGetRoot(page);
}
