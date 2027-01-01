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

// Menu.c
function void Prog_CloseMenu(Prog_State *state);
function void Prog_OpenCommandMenu(Prog_State *state, const Prog_MenuCommand *items, u32 count, UI_Vec2 at);
function b32 Prog_MenuPinned(const Prog_State *state, String label);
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
function Prog_GroupBy Prog_GroupingOf(Prog_CommandKind kind);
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
