#pragma once

// What the views are put together from: colors, sizes, icons, buttons, fields and popups.

#include "Meta/Icons.meta.h"
#include "Widgets/Motion.h"

// A single-line text field. Offsets are bytes into `text`; names never reach the buffer size on any file system.
// ponytail: one step of undo, which Redo takes back; keep a stack of steps if one falls short.
typedef struct Prog_TextEdit {
    u8 text[Prog_TextEditBytes];
    u32 length;
    u32 cursor;
    u32 anchor;
    u32 version;  // bumped by every change to the text
    // The text before the last change, a run of typing counting as one, or once undone the text the undo replaced.
    u8 other[Prog_TextEditBytes];
    u32 otherLength;
    u32 otherCursor;
    b8 undoable;
    b8 undone;    // Redo swaps it back
    b8 typing;    // the last change typed a character, which the next typed one joins
} Prog_TextEdit;

typedef struct Prog_Theme {
    R_Color window;        // cleared behind everything
    R_Color background;    // toolbar and list base
    R_Color inner;         // fields inside panels, such as the palette's
    R_Color caption;       // the tab strip and the bar above the sidebar
    R_Color menu;          // context menus, which cover other content
    R_Color panel;         // sidebar and bottom pills
    R_Color alternateRow;
    R_Color separator;
    R_Color selection;
    R_Color focus;         // outline of the focused row
    R_Color tabBorder;     // outline of the shown tab, which the strip's bottom line and the sidebar's edge continue
    R_Color text;
    R_Color textDim;
    R_Color textHeading;   // sidebar section titles
    R_Color textMatch;     // letters a filter matched
    R_Color marquee;       // the box drawn by dragging across rows
    R_Color accent;        // what is on, chosen or to be done, and how far something is
    R_Color track;         // scroll bars, and the bar behind how far a file has played
    R_Color outline;       // the edge of a control
    R_Color danger;        // actions that cannot be undone
    R_Color icon;
    R_Color iconDisabled;
    R_Color file;          // the names of files in the lists
    R_Color folder;        // and of folders
    R_Color contentHover;  // the text of an item under the pointer
    R_Color contentSelection;
    R_Color contentDisabledSelection;  // of a selected item that would do nothing now
    R_Color outlineHover;  // of one under the pointer
    R_Color outlineSelection;          // of a box typed in, and of the one chosen of several
    R_Color outlineDisabledSelection;
    R_Color matchHover;    // letters a filter matched, in an item under the pointer
    R_Color matchSelection;
    R_Color matchDisabledSelection;
    R_Color codeKeyword;   // the inspector's code: keywords, strings, numbers and headings; comments take textDim
    R_Color codeString;
    R_Color codeNumber;
    R_Color codeHeading;
    // Grays whose brightness is an amount: how strongly an item under the pointer lights up, and how much shows of a
    // hidden item and of one that would do nothing now.
    R_Color hoverAmount;
    R_Color hiddenAmount;
    R_Color disabledAmount;
} Prog_Theme;

// The tints as the settings give them, each at its opacity: the transparent theme's window over what is behind it, and the floating boxes'
// over the blur under them, in every theme. Their colors are the scheme's unless the settings give their own. The floating boxes' tint and
// blur are Sonora's popovers': the surface color at 82% over a blur of a gaussian's spread of 8 pixels, which keeps their text readable over
// whatever is under them while it still shows through softened.
#define Prog_DefaultGlassOpacity 0.8f
#define Prog_DefaultPopupOpacity 0.6f
#define Prog_DefaultGlassBlur 8

// How strong a layer of the text's color each part of a control is, Prog_Ink's amounts.
#define Prog_Ink_Hover 0.055f     // what the pointer is over
#define Prog_Ink_Active 0.09f     // what is pressed, and the one chosen of several
#define Prog_Ink_Well 0.06f       // the bed the choices of a segmented control lie in, and a box not ticked
#define Prog_Ink_Soft 0.075f      // a button that is filled at rest
#define Prog_Ink_Track 0.16f      // what a slider's knob runs on, and a switch that is off
#define Prog_Ink_Edge 0.14f       // a control's edge
#define Prog_Ink_EdgeHover 0.34f

typedef struct Prog_Metrics {
    f32 line;        // font line height
    f32 row;         // list rows and the column header
    f32 bar;         // tab strip and toolbar
    f32 pill;        // bottom filter and status pills
    f32 separator;
    f32 stroke;      // the outlines of panels, tabs, boxes and popups
    f32 sidebar;
    f32 inset;       // list rows to the list edges
    f32 gap;         // text padding inside cells and buttons
    f32 iconSlot;    // reserved for file icons
    // How round the corners are, by what it is, so that one thing lies in another with the same room between their curves.
    f32 radius;      // rows, small buttons and what lies in a popup
    f32 control;     // buttons with words, fields and pickers
    f32 panel;       // what floats: menus, popups and cards
    f32 surface;     // dialogs
    f32 scale;
    const R_Font *font;
    const R_Font *detail;  // the details columns beside the names
    const R_Font *section; // the sidebar's section titles, Sonora's small text
    const R_Font *title;   // the Settings screen's page titles, Sonora's title text
    const R_Font *icons;
    const R_Font *iconsSmall;
    const R_Font *iconsMedium;
} Prog_Metrics;

// The sidebar's width before its edge is dragged, in logical pixels.
#define Prog_SidebarDefault 195.0f

// How a popup that comes into place looks: how large, from its center, how opaque and how far below its place.
typedef struct Prog_PopupLook {
    f32 scale;
    f32 opacity;
    f32 lift;
} Prog_PopupLook;

// How a button is filled.
typedef enum Prog_ButtonKind {
    Prog_ButtonKind_Ghost,    // nothing until the pointer is over it, as a toolbar's
    Prog_ButtonKind_Outline,  // an edge, for one of several things to do
    Prog_ButtonKind_Soft,     // a faint fill, for the one thing to do on a line
    Prog_ButtonKind_Primary,  // the accent, for the answer that goes ahead
    Prog_ButtonKind_Danger,   // and the one that cannot be undone
    Prog_ButtonKind_Count,
} Prog_ButtonKind;

// How far a button is lit by the pointer and how far it gives under a press, each from 0 to 1.
typedef struct Prog_Feel { f32 hover, press; } Prog_Feel;

// A popup's box: where it is, from the corner of the block it is built in, which is the window for most, and how it looks.
typedef struct Prog_Popup {
    f32 x, y, width, height;
    f32 radius;
    f32 opacity;
    f32 scale;          // how large it is drawn, from its center; 0 for its own size
    f32 lift;           // how far below its place it is drawn
    b32 stays;          // it is not faded away once it is no longer built, as what goes by an animation of its own
    f32 edge;           // its outline's thickness; 0 for none, as where Prog_PopupEdge draws it over the rows
    R_Color fill;
    UI_Padding padding;
    b32 noShadow;
    b32 noBlur;         // its fill is to be read over what is under it as it is
} Prog_Popup;

// Where a scroll bar's track runs along the right edge of a view: a small margin above and below, and the lane the thumb takes presses in.
#define Prog_ScrollMargin(s) floorf(4.0f * (s) + 0.5f)
#define Prog__ScrollLane(s) floorf(12.0f * (s) + 0.5f)

// A press or a drag in a field's text this frame, `here` when there is one: the byte it is at, and as the block's interaction has them how many
// presses it is in a row, the keys held, with Shift while it drags, which extends the selection, and its order among this frame's input.
typedef struct Prog_EditPress {
    b32 here;
    u32 at;
    u32 count;
    KeyMods mods;
    u64 order;
} Prog_EditPress;

// What the pointer did in a row of choices this frame: the button it is over, or NULL, with its place, and the place of the one it clicked, with
// the click's order among this frame's.
typedef struct Prog_Choice {
    UI_Block *hot;
    u32 hotIndex;
    b32 clicked;
    u32 index;
    u64 order;
} Prog_Choice;

// How a question was answered this frame: `answered` when it was, `confirmed` for the answer that goes ahead rather than Cancel or a press
// outside it, `other` for the one between them, and `order`, the click's order among this frame's.
typedef struct Prog_Answer { b32 answered, confirmed, other; u64 order; } Prog_Answer;

// A button of a question answered by typing; `unable` while it would do nothing.
typedef struct Prog_DialogChoice { String text; Prog_ButtonKind kind; b32 unable; } Prog_DialogChoice;

// Where a stack of cards goes: the box from whose bottom right corner it rises, `margin` in from it, and the top of the stack so far.
typedef struct Prog_CardStack {
    R_Rect corner;
    f32 margin;
    f32 bottom;
} Prog_CardStack;

// What a toast says, a notice at the window's foot, and what can be done with it.
typedef struct Prog_Toast {
    u64 id;            // keys it for as long as it shows
    String icon;
    R_Color tint;      // the icon's, which alone has the color of what kind of notice it is
    String title, message;
    String action;     // the label of a button of its own; empty for none
    u32 count;         // how many times it came
    b8 mutes;          // it has the button that keeps its kind from showing again
    b8 going;          // it is on its way out
} Prog_Toast;

// Where the toasts go, from the window's corner: the front one's left edge and its foot, and how high the open stack may reach.
typedef struct Prog_ToastsPlace { f32 x, top, bottom, width; } Prog_ToastsPlace;

// The parts of a toast that take a press.
typedef enum Prog_ToastPart {
    Prog_ToastPart_None,
    Prog_ToastPart_Close,
    Prog_ToastPart_Action,
    Prog_ToastPart_Copy,
    Prog_ToastPart_Mute,
    Prog_ToastPart_Count,
} Prog_ToastPart;

// What the pointer did with the toasts this frame: whether it is on them, which opens the stack, the button clicked, of the toast `id`, with the
// click's order among this frame's, and the button under it, for its tip.
typedef struct Prog_ToastsShown {
    b32 open;
    u64 id, order;
    Prog_ToastPart pressed, hot;
    const UI_Block *button;
} Prog_ToastsShown;

// Theme.c
function const Prog_Theme *Prog_CurrentTheme(void);
function R_Color Prog_CaptionInk(const Prog_Theme *theme);
function R_Color Prog_SheetTint(b32 transparent);
function void Prog_ApplyTheme(UI_Context *ui, b32 transparent);
function R_Color Prog_OnAccent(void);
function R_Color Prog_InkOn(R_Color fill);
function b32 Prog_DarkTheme(void);
function R_Color Prog_Mix(R_Color from, R_Color to, f32 amount);
function R_Color Prog_Ink(f32 amount);
function R_Color Prog_HoverInk(f32 amount);
function R_Color Prog_TextSelection(void);
function R_Color Prog_ControlEdge(f32 hover);
function R_Color Prog_PopupLine(void);

// Metrics.c
function f32 Prog_RowHeight(const R_Font *font, f32 scale);
function f32 Prog_Roomy(const R_Font *font, f32 design, f32 lines, f32 scale);
function Prog_Metrics Prog_DefaultMetrics(const R_Font *font, const R_Font *icons, f32 scale);
function f32 Prog_CaretWidth(const Prog_Metrics *m);
function UI_Block *Prog_Box(UI_Size width, UI_Size height, UI_Layout layout, R_Color background, UI_Flags flags);
function void Prog_Spacer(UI_Size width, UI_Size height);
function void Prog_LabelPadded(String text, UI_Size width, f32 height, f32 left, f32 right, R_Color color, f32 alignX);
function R_Color Prog_FloatingFill(void);
function R_Color Prog_ReadableFill(void);
function f32 Prog_FloatingBlur(const Prog_Metrics *m);
function void Prog_Label(String text, UI_Size width, f32 height, f32 padding, R_Color color, f32 alignX);

// Icon.c
function String Prog_FoldGlyph(UI_Key key, b32 open);
function void Prog_SmallIcon(String icon, f32 width, f32 height, R_Color color, f32 alignX, const Prog_Metrics *m);
function void Prog_SortArrow(b32 down, f32 width, f32 height, R_Color color, const Prog_Metrics *m);
function void Prog_IconBlock(String icon, f32 width, f32 height, R_Color color, f32 alignX, const Prog_Metrics *m);
function void Prog_SearchIcon(f32 width, f32 height, R_Color color, f32 alignX, f32 down, const Prog_Metrics *m);
function void Prog_DashedOutline(f32 width, f32 height, f32 inset, R_Color color, const Prog_Metrics *m);
function void Prog_StatusIcon(String icon, f32 width, f32 height, R_Color color, const Prog_Metrics *m);
function void Prog_IconRect(f32 x, f32 y, f32 width, f32 height, R_Color color, f32 border, f32 radius);

// Label.c
function u32 Prog_WrapName(Arena *arena, const R_Font *font, String text, f32 width, String *lines, u32 most);
function String Prog_Ellipsize(Arena *arena, const R_Font *font, String text, f32 width);
function String Prog_EllipsizeMiddle(Arena *arena, const R_Font *font, String text, f32 width);
function void Prog_MarkedText(String text, const u8 *marks, const R_Font *font, f32 height, R_Color color);
function void Prog_MarkedLabel(Arena *frame, String text, String search, const R_Font *font, f32 height, R_Color color, b32 faded, const Prog_Metrics *m);
function u32 Prog_WrapLines(Arena *arena, const R_Font *font, String text, f32 first, f32 width, String *lines, u32 most);

// Popup.c
function i32 Prog_WheelNotches(const UI_Block *block);
function Prog_PopupLook Prog_PaletteLook(f32 fade, UI_Key key);
function Prog_PopupLook Prog_PopupOpening(UI_Key key, const Prog_Metrics *m);
function Prog_PopupLook Prog_DialogOpening(UI_Key key, const Prog_Metrics *m);
function UI_Leave Prog_PopupLeave(const Prog_Metrics *m);
function f32 Prog_SlideCap(const Prog_Metrics *m);
function UI_Interaction Prog_Backdrop(UI_Key key, UI_Flags flags);
function UI_Block *Prog_PopupBox(UI_Key key, const Prog_Popup *popup, UI_Flags flags, const Prog_Metrics *m);
function void Prog_PopupEdge(UI_Key key, const Prog_Popup *popup, const Prog_Metrics *m);
function void Prog_DropShadow(UI_Key key, f32 x, f32 y, f32 width, f32 height, f32 radius, Prog_PopupLook look, UI_Leave leave, const Prog_Metrics *m);
function void Prog_CardShadow(R_Rect corner, R_Rect view, f32 x, f32 y, f32 width, f32 height, f32 opacity, const Prog_Metrics *m);

// Button.c
// How much of a control that cannot be used now shows.
#define Prog_DisabledOpacity 0.45f
function f32 Prog_ToolbarButtonWidth(const Prog_Metrics *m);
function f32 Prog_ButtonRadius(const Prog_Metrics *m);
function f32 Prog_ToolbarButtonHeight(const Prog_Metrics *m);
function f32 Prog_SidebarPad(const Prog_Metrics *m);
function f32 Prog_SidebarIndent(const Prog_Metrics *m);
function f32 Prog_SidebarFooterHeight(const Prog_Metrics *m);
function f32 Prog_SidebarIconGap(const Prog_Metrics *m);
function f32 Prog_ToggleRoom(const Prog_Metrics *m);
function Prog_Feel Prog_FeelOf(UI_Key key, b32 hot, b32 pressed);
function R_Color Prog_Wash(Prog_Feel feel);
function R_Color Prog_RowWash(UI_Key key, b32 chosen, b32 hot);
function void Prog_SetNextGive(Prog_Feel feel);
function UI_Interaction Prog_TextButton(String identity, String text, const R_Font *font, UI_Size width, f32 height, f32 padding,
                                        R_Color color, R_Color hotColor, R_Color disabledColor, b32 enabled, const Prog_Metrics *m);
function R_Color Prog_Fade(R_Color color, f32 opacity);
function R_Color Prog_DropWashed(R_Color color, f32 into);
function f32 Prog_DialogButtonWidth(String text, const Prog_Metrics *m);
function UI_Interaction Prog_WordButton(UI_Key key, String text, String icon, Prog_ButtonKind kind, f32 height, b32 enabled, const Prog_Metrics *m);
function f32 Prog_WordButtonWidth(String text, String icon, f32 height, const Prog_Metrics *m);
function f32 Prog_DialogButtonHeight(const Prog_Metrics *m);
function UI_Interaction Prog_DialogButton(UI_Key key, String text, Prog_ButtonKind kind, b32 enabled, const Prog_Metrics *m);
function f32 Prog_ActionButtonWidth(String text, const Prog_Metrics *m);
function UI_Interaction Prog_ActionButton(String identity, String text, b32 enabled, const Prog_Metrics *m);
function f32 Prog_StripHeight(const Prog_Metrics *m);
function f32 Prog_TitleStripHeight(const Prog_Metrics *m);
function UI_Interaction Prog_IconButton(String identity, String icon, R_Color color, b32 enabled, const Prog_Metrics *m);
function UI_Interaction Prog_CloseButton(String identity, const Prog_Metrics *m);
function UI_Vec2 Prog_CloseCrossMiddle(f32 width, f32 height, const Prog_Metrics *m);
function void Prog_CloseCross(f32 width, f32 height, R_Color color, const Prog_Metrics *m);
function f32 Prog_ChipHeight(const Prog_Metrics *m);
function f32 Prog_ChipWidth(String text, const Prog_Metrics *m);
function void Prog_Chip(String text, f32 slotHeight, b32 lit, b32 idle, const Prog_Metrics *m);
function UI_Interaction Prog_SettingsButton(String identity, String label, String icon, b32 enabled, const Prog_Metrics *m);

// Toggle.c
function f32 Prog_SwitchWidth(const Prog_Metrics *m);
function UI_Interaction Prog_Switch(UI_Key key, b32 on, const Prog_Metrics *m);
function f32 Prog_CheckSize(const Prog_Metrics *m);
function UI_Interaction Prog_CheckBox(UI_Key key, b32 on, b32 partly, b32 hot, UI_Flags flags, const Prog_Metrics *m);
function void Prog_RadioMark(UI_Key key, b32 on, b32 hot, const Prog_Metrics *m);
function f32 Prog_SliderKnob(const Prog_Metrics *m);
function void Prog_Knob(f32 x, f32 y, f32 width, f32 height, R_Color color, const Prog_Metrics *m);
function void Prog_SliderBar(f32 x, f32 width, f32 height, f32 at, Prog_Feel feel, const Prog_Metrics *m);
function void Prog_ChoiceBed(UI_Key key, f32 x, f32 y, f32 width, f32 height, f32 radius, const Prog_Metrics *m);
function Prog_Choice Prog_ChoiceGroup(const String *keys, const String *labels, const R_Font *const *fonts, u32 count, u32 chosen, const Prog_Metrics *m);

// Edit.c
function String Prog_EditText(const Prog_TextEdit *edit);
function u32 Prog_EditStep(const Prog_TextEdit *edit, u32 at, i32 step);
function void Prog_EditReplace(Prog_TextEdit *edit, const u8 *bytes, u32 count);
function void Prog_EditSwap(Prog_TextEdit *edit, b32 redo);
function void Prog_EditInsert(Prog_TextEdit *edit, rune c);
function b32 Prog_IsWordByte(u8 c);
function void Prog_EditClick(Prog_TextEdit *edit, u32 at, KeyMods mods, u32 pressCount);
function void Prog_EditPaste(Prog_TextEdit *edit);
function u32 Prog_EditWordStep(const Prog_TextEdit *edit, u32 at, i32 step);

// Field.c
function f32 Prog_FieldHeight(const Prog_Metrics *m);
function f32 Prog_FieldInset(const Prog_Metrics *m);
function UI_Block *Prog_FieldBox(UI_Key key, UI_Size width, f32 height, b32 typing, b32 wrong, UI_Flags flags, const Prog_Metrics *m);
function void Prog_FieldText(const Prog_TextEdit *edit, String hint, f32 height, b32 caret, const Prog_Metrics *m);
function void Prog_EditContents(const Prog_TextEdit *edit, f32 x, f32 y, b32 caret, const Prog_Metrics *m);
function Prog_EditPress Prog_EditPressIn(UI_Block *block, const Prog_TextEdit *edit, f32 x, const Prog_Metrics *m);

// Dropdown.c
function UI_Interaction Prog_SettingsPicker(Arena *frame, UI_Key key, String label, b32 open, f32 width, const Prog_Metrics *m);

// ScrollBar.c
function f32 Prog_ListScrollBar(f32 *grab, String identity, f32 x, f32 y, f32 width, f32 bar, f32 track, f32 thumb, f32 at, f32 scrolled, f32 total);
function UI_Block *Prog_ScrollThumb(UI_Key key, f32 x, f32 y, f32 length, f32 opacity, f32 s);
function b32 Prog_ScrollBarNear(UI_Key key, const UI_Block *view, f32 s);
function void Prog_ScrollBar(UI_Block *view, f32 pitch, String name, f32 opacity, const Prog_Metrics *m);
function f32 Prog_ScrollGutter(const Prog_Metrics *m);

// Progress.c
function void Prog_FillBar(String label, f32 fraction, const Prog_Metrics *m);

// Dialog.c
function f32 Prog_DialogPad(const Prog_Metrics *m);
function UI_Interaction Prog_DialogBackdrop(UI_Key key, f32 opacity);
function UI_Block *Prog_DialogBox(UI_Key key, f32 width, f32 height, f32 top, Prog_PopupLook look, const Prog_Metrics *m);
function UI_Block *Prog_DialogFoot(const Prog_Metrics *m);
function f32 Prog_DialogButtonGap(const Prog_Metrics *m);
function Prog_Answer Prog_Question(String identity, String icon, String title, const String *details, u32 detailCount, String note, String refusal, String other, String answer,
                                   Prog_ButtonKind kind, const Prog_Metrics *m);
function Prog_Choice Prog_AskText(String identity, String title, const Prog_TextEdit *edit, String hint, String wrong, b32 caret, const Prog_DialogChoice *choices, u32 count,
                                  const Prog_Metrics *m);

// Toast.c
function Prog_ToastsShown Prog_Toasts(Arena *frame, const Prog_Toast *toasts, u32 count, Prog_ToastsPlace place, b32 mayOpen, const Prog_Metrics *m);

// Sheet.c
function void Prog_WidgetSheet(Arena *frame, const Prog_Metrics *m);
