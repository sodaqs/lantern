#pragma once

// The context menus, the system's and Lantern's own.

// An item of Lantern's own menus, which queues `kind` with `row`; Prog_CommandKind_None is a separator.
typedef struct Prog_MenuCommand {
    enum16(Prog_CommandKind) kind;
    u64 row;
    String label;  // the command's label when empty
    b32 checked;
    String icon;   // a glyph of the icon font before the label, or none
    b8 toggle;     // shows `checked` as a box at the row's end rather than a check before the label
    b8 radio;      // with toggle, the box is round and chosen shows a dot, as one of the choices around it
    b8 disabled;
    b8 danger;     // in the danger color, as it takes something away
    String mouse;  // a mouse button that does it too, in a chip before the hotkeys'
    enum16(Prog_CommandKind) hotkeysOf;  // the command whose hotkeys its chips show, when not its own
    u64 panel;     // the panel (an id) it acts on, when not the active one, as the inspector's own panel for the folder it shows
} Prog_MenuCommand;

// The buttons the quick actions' row of the selection's menu can show, by their names in menus.quick.order.
typedef enum Prog_QuickAction {
    Prog_QuickAction_Cut,
    Prog_QuickAction_Copy,
    Prog_QuickAction_Rename,
    Prog_QuickAction_Delete,
    Prog_QuickAction_Count,
} Prog_QuickAction;

// The context menu, Lantern's own or the system's, and the editor of the system's.
typedef struct Prog_MenuState {
    Arena arena;          // its items and rows, until it closes
    P_ContextMenu content;
    b32 open;
    UI_Vec2 at;
    u64 *rows;            // directory entries the menu acts on
    u64 rowCount;
    String target;        // the folder a sidebar item's menu acts on instead, in arena
    b8 miller;            // and it is a Miller column's item, whose Rename goes to its folder to rename it there
    u32 sidebar;          // or one more than the sidebar group of the item, sidebarIndex, whose Rename edits its row
    u64 sidebarIndex;
    u32 path[8];          // the open submenu item at each level
    R_Rect rects[9];      // each open level's panel in the last build, empty past the last one
    b32 apart[9];         // each submenu that could not sit against its opener's panel in the last build, whose opener is then lit
    u32 square[9];        // each level's corners that the submenu joined to it squared off in the last build, as R_Shape flags
    b32 quick;            // it shows the row of quick actions
    u32 quickDrag;        // with the menu editor open, the shown quick action dragged by its dots, plus one; 0 for none
    u32 expanded[32];     // with the menuInline option, the items whose submenus are open, in the order they were opened
    u32 expandedCount;
    f32 top;              // with the menuInline option, where the menu opened, which it keeps as it grows; set for serial + 1 in topSerial
    u32 topSerial;
    u32 serial;           // counts the menus opened, which keys their rows' scrolling afresh
    b32 reveal;           // the keyboard moved the highlight, which the list scrolls to
    // The system menu commands pinned to the top of every system menu, by label, saved as MenuPins.conf.
    Arena pinArena;
    ArrayStr pins;
    // What the menu editor did to the system menus' top level, by the items' labels: those hidden (MenuHidden.conf), and the order the editor
    // left them in (MenuOrder.conf), which they keep in the places they take between the items it never saw.
    Arena hiddenArena;
    ArrayStr hidden;
    Arena orderArena;
    ArrayStr order;
    // The menu editor, open in the place of the menu it was opened from (editAt): that menu's top level by label, in the order shown and
    // the system's own, whether each opens a submenu, and the row being dragged, plus one.
    b32 editing;
    R_Rect editAt;
    Arena editArena;
    ArrayStr editLabels;
    ArrayStr editSystem;
    P_Image *editIcons;  // the icon of each of editSystem's items, as the menu had it
    b8 *editSubs;
    u32 editDrag;
    P_ContextMenu base;   // the open menu's items before they were put in the order of the pins
    UI_Vec2 pointer;      // where the pointer was in the last build, as only its moving decides the highlight
    b32 pointerMoved;
    String moved;         // the label of the item last pinned or unpinned, in arena, which slides to its place lit
    u32 depth;            // open submenu levels below the top one
    u32 highlight;        // item index, or UINT32_MAX for none
    Prog_MenuCommand *commands;  // per item of Lantern's own menus; NULL for the system's
    UI_Key hot;           // hot block when the menu was last built
    Prog_TextEdit search; // typed into a system menu, which then shows only its top items holding it
    enum16(Prog_CommandKind) opener;  // the button whose menu is open, which stays lit; None for other menus
    f32 right;            // when nonzero, the right edge the top level lines up with
    // A menu opened at the pointer or at a row turns to open up from it, or left of it, where it has no room below or to the right, as the
    // system's do, its bottom then at `above`: the pointer, or the top of the row.
    b32 flips;
    f32 above;
    // Set by the app so that the first listing loads shell extensions in the background; the first context menu would otherwise stall on them.
    b32 warm;
} Prog_MenuState;

// Menu.c
function void Prog_CloseMenu(Prog_State *state);
function void Prog_OpenCommandMenu(Prog_State *state, const Prog_MenuCommand *items, u32 count, UI_Vec2 at);
function b32 Prog_MenuPinned(const Prog_State *state, String label);
function void Prog_TranslateMenuLists(Prog_State *state, b32 toEnglish);
function b32 Prog_MenuIsExpanded(const Prog_State *state, u32 index);
function i64 Prog_ListPlace(const ArrayStr *list, String label);
function void Prog_TranslateOwnItems(Prog_State *state);
function void Prog_ApplyMenuPins(Prog_State *state);
function u32 Prog_MenuVisible(const P_ContextMenu *menu, u32 first, u32 count, String filter, u32 *out);
function String Prog_MenuFilter(const Prog_State *state, u32 level);
function const P_MenuItem *Prog_MenuItemAt(const Prog_State *state, u32 index);
function b32 Prog_MenuInline(const Prog_State *state);
function u32 Prog_MenuInlineRoom(const Prog_State *state);
function u32 Prog_MenuInlineVisible(const Prog_State *state, u32 *out, u8 *depths);
function u32 Prog_MenuOwner(const Prog_State *state, u32 index);
function void Prog_MenuToggleExpanded(Prog_State *state, u32 index);
function void Prog_MenuMove(Prog_State *state, i32 step);
function void Prog_MenuEnter(Prog_State *state);
function String Prog_RowsFolder(Prog_State *state, Arena *arena, u64 *rows, u64 *count, String *names);
function b32 Prog_QuickActionsDefault(const Prog_State *state);

// MenuItems.c
function b32 Prog_CommandChecked(const Prog_State *state, Prog_CommandKind kind);
function String Prog_CrumbTarget(Prog_State *state, u64 row);
function void Prog_OpenProgramMenu(Prog_State *state, const Prog_Command *command);
function void Prog_MenuDropRepeats(Prog_State *state);
function void Prog_MenuPrepend(Prog_State *state, P_MenuItem item, String icon);
function void Prog__MenuAddArchive(Prog_State *state);
function void Prog__MenuAddVideo(Prog_State *state);
function void Prog_MenuAddGroups(Prog_State *state, b32 folders);
function void Prog__MenuAddViews(Prog_State *state);
function b32 Prog_PathMenuArgs(String path, String *folder, String *name);

// ContextMenu.c
function void Prog_WarmMenu(Prog_State *state);
function void Prog_OpenMenu(Prog_State *state, const Prog_Command *command);
function void Prog_InvokeMenu(Prog_State *state, u32 index);

// MenuEditor.c
function void Prog_MenuEditor(Prog_State *state, const Prog_Metrics *m);

// MenuPanel.c
function UI_Block *Prog_JoinPiece(R_Rect rect, f32 mirror, UI_Vec2 origin, R_Color background, UI_Flags flags);
function String Prog_QuickActionIcon(u32 action);
function void Prog_ContextMenu(Prog_State *state, const Prog_Metrics *m);

// MenuInput.c
function void Prog_MenuPress(Prog_State *state, const PlatformEvent *event);
function b32 Prog_MenuEditorInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_MenuInput(Prog_State *state, const PlatformEvent *event, u64 order);
