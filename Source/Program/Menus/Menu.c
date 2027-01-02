// The context menu's items as they are shown: filtered, pinned, hidden and put in the user's order.

function void Prog_CloseMenu(Prog_State *state)
{
    if (state->menu.open) P_ContextMenuClose(&state->menu.content);
    state->menu.quick = false;
    ArenaClear(&state->menu.arena);
    state->menu.content = (P_ContextMenu){0};
    state->menu.open = false;
    MemZero(state->menu.rects, sizeof(state->menu.rects));
    state->menu.rows = NULL;
    state->menu.target = (String){0};
    state->menu.miller = false;
    state->menu.sidebar = 0;
    state->menu.commands = NULL;
    state->menu.rowCount = 0;
    state->menu.depth = 0;
    state->menu.expandedCount = 0;
    state->menu.highlight = UINT32_MAX;
    state->menu.opener = Prog_CommandKind_None;
    state->menu.right = 0;
    state->menu.search = (Prog_TextEdit){0};
    state->menu.base = (P_ContextMenu){0};
    state->menu.moved = (String){0};
    ++state->menu.serial;
}

function b32 Prog_MenuPinned(const Prog_State *state, String label)
{
    for (u64 i = 0; label.length && i < state->menu.pins.header.count; ++i) if (StrIsEqual(state->menu.pins.v[i], label)) return true;
    return false;
}

// The menu items pinned, hidden and moved, which are kept by the text shown, from the shown language to English or back.
function void Prog_TranslateMenuLists(Prog_State *state, b32 toEnglish)
{
    struct { Arena *arena; ArrayStr *list; } lists[] = { { &state->menu.pinArena, &state->menu.pins }, { &state->menu.hiddenArena, &state->menu.hidden }, { &state->menu.orderArena, &state->menu.order } };
    Scratch scratch = GetScratch();
    for (u32 l = 0; l < CArrayCount(lists); ++l) {
        String *items = ArenaPushArray(scratch.arena, lists[l].list->header.count + 1, String);
        for (u64 i = 0; i < lists[l].list->header.count; ++i) items[i] = toEnglish ? Prog_Untr(lists[l].list->v[i]) : Prog_Tr(lists[l].list->v[i]);
        Prog_SetList(lists[l].arena, lists[l].list, items, lists[l].list->header.count);
    }
    ReleaseScratch(scratch);
}

// With inline submenus, whether the submenu of `index` is open under it.
function b32 Prog_MenuIsExpanded(const Prog_State *state, u32 index)
{
    for (u32 i = 0; i < state->menu.expandedCount; ++i) if (state->menu.expanded[i] == index) return true;
    return false;
}

// Where `label` is in `list`, or -1.
function i64 Prog_ListPlace(const ArrayStr *list, String label)
{
    for (u64 i = 0; label.length && i < list->header.count; ++i) if (StrIsEqual(list->v[i], label)) return (i64)i;
    return -1;
}

function b32 Prog__QuickActionItem(const Prog_State *state, const P_MenuItem *item);

// `base` as the menu editor left it: the top level without its hidden items, and those it ordered in its order, in the places they had
// between the rest; the submenus as they are. The quick actions' row, while it shows, takes the items it stands for.
function P_ContextMenu Prog__ShapeMenu(Prog_State *state, P_ContextMenu base)
{
    if (!state->menu.hidden.header.count && !state->menu.order.header.count && !state->menu.quick) return base;
    Arena *frame = &state->frameArena;
    u32 *roots = ArenaPushArray(frame, base.rootCount + 1, u32), kept = 0;
    for (u32 i = 0; i < base.rootCount; ++i) {
        if (!base.items[i].separator && Prog_ListPlace(&state->menu.hidden, base.items[i].label) >= 0) continue;
        if (state->menu.quick && Prog__QuickActionItem(state, &base.items[i])) continue;
        roots[kept++] = i;
    }
    // The ordered ones fill their own places again, sorted by where the order has them.
    u32 *slots = ArenaPushArray(frame, kept + 1, u32), *moved = ArenaPushArray(frame, kept + 1, u32), count = 0;
    for (u32 k = 0; k < kept; ++k) {
        const P_MenuItem *item = &base.items[roots[k]];
        if (!item->separator && Prog_ListPlace(&state->menu.order, item->label) >= 0) slots[count] = k, moved[count++] = roots[k];
    }
    for (u32 a = 1; a < count; ++a) {
        u32 take = moved[a];
        i64 rank = Prog_ListPlace(&state->menu.order, base.items[take].label);
        u32 b = a;
        for (; b > 0 && Prog_ListPlace(&state->menu.order, base.items[moved[b - 1]].label) > rank; --b) moved[b] = moved[b - 1];
        moved[b] = take;
    }
    for (u32 j = 0; j < count; ++j) roots[slots[j]] = moved[j];
    u32 children = base.count - base.rootCount;
    P_MenuItem *items = ArenaPushArray(frame, kept + children + 1, P_MenuItem);
    for (u32 k = 0; k < kept; ++k) items[k] = base.items[roots[k]];
    for (u32 c = 0; c < children; ++c) items[kept + c] = base.items[base.rootCount + c];
    for (u32 i = 0; i < kept + children; ++i) if (items[i].childCount) items[i].firstChild = items[i].firstChild - base.rootCount + kept;
    return (P_ContextMenu){ .items = items, .count = kept + children, .rootCount = kept, .native = base.native };
}

// The system's menu items that are Lantern's own, as Linux's are, in the language shown; these are their English texts, for the language files.
global const String Prog__OwnMenuWords[] = { TrInit("Open"), TrInit("Open With"), TrInit("Open in Terminal"), TrInit("Cut"), TrInit("Copy"), TrInit("Duplicate"),
                                             TrInit("Copy As Path"), TrInit("Rename"), TrInit("Trash"), TrInit("Delete"), TrInit("Paste"), TrInit("New"),
                                             TrInit("Folder"), TrInit("File"), TrInit("Eject"), TrInit("Disconnect"), TrInit("Set as Default"), TrInit("Scripts"), TrInit("Open as Root") };

function void Prog_TranslateOwnItems(Prog_State *state)
{
    (void)Prog__OwnMenuWords;
    for (u32 i = 0; state->menu.open && i < state->menu.content.count; ++i) {
        if (state->menu.content.items[i].own) state->menu.content.items[i].label = Prog_Tr(state->menu.content.items[i].label);
    }
}

// The open system menu in its pinned order: the pinned items first, in the order they were pinned, then a line and the rest as the system gave
// them; their submenus' children follow unchanged. Its icons are worked out again for the new places.
function void Prog_ApplyMenuPins(Prog_State *state)
{
    if (state->menu.commands || !state->menu.open) return;
    if (!state->menu.base.items) state->menu.base = state->menu.content;
    P_ContextMenu base = Prog__ShapeMenu(state, state->menu.base);
    u32 *order = ArenaPushArray(&state->frameArena, base.rootCount + (u32)state->menu.pins.header.count + 1, u32);
    b8 *taken = ArenaPushArray(&state->frameArena, base.rootCount + 1, b8);
    u32 pinned = 0;
    // A command the menu holds twice, as some handlers add theirs twice, shows once, pinned.
    // An item of a submenu, pinned where submenus open inside the menu, shows at the top as well as in its submenu.
    u32 liftedCount = 0;
    for (u64 p = 0; p < state->menu.pins.header.count; ++p) {
        b32 placed = false;
        for (u32 i = 0; i < base.rootCount; ++i) {
            if (taken[i] || base.items[i].separator || !StrIsEqual(base.items[i].label, state->menu.pins.v[p])) continue;
            taken[i] = true;
            if (!placed) order[pinned++] = i;
            placed = true;
        }
        for (u32 i = base.rootCount; i < base.count && !placed; ++i) {
            if (base.items[i].separator || !StrIsEqual(base.items[i].label, state->menu.pins.v[p])) continue;
            ++liftedCount;
            order[pinned++] = i;
            placed = true;
        }
    }
    u32 line = pinned && pinned - liftedCount < base.rootCount ? 1 : 0;
    P_MenuItem *items = ArenaPushArray(&state->menu.arena, base.count + pinned + line, P_MenuItem);
    // Which submenus are open goes by the items, whose places change.
    P_MenuItem *was = state->menu.content.items;
    u32 wasCount = state->menu.content.count, wasOpen[CArrayCount(state->menu.expanded)], wasOpenCount = state->menu.expandedCount;
    for (u32 i = 0; i < wasOpenCount; ++i) wasOpen[i] = state->menu.expanded[i];
    u32 at = 0;
    for (u32 i = 0; i < pinned; ++i) items[at++] = base.items[order[i]];
    if (line) items[at++] = (P_MenuItem){ .separator = true };
    for (u32 i = 0; i < base.rootCount; ++i) if (!taken[i]) items[at++] = base.items[i];
    // The children follow the top level, which has the line more and the second copies fewer.
    u32 roots = at;
    for (u32 i = base.rootCount; i < base.count; ++i) items[at++] = base.items[i];
    for (u32 i = 0; i < at; ++i) if (items[i].childCount) items[i].firstChild = items[i].firstChild - base.rootCount + roots;
    u32 wasRoots = state->menu.content.rootCount;
    state->menu.content.items = items;
    state->menu.content.count = at;
    state->menu.content.rootCount = roots;
    // Open submenus stay open: each is found again by its item, at the top level or in a submenu as it was.
    state->menu.expandedCount = 0;
    for (u32 k = 0; k < wasOpenCount && was; ++k) {
        u32 o = wasOpen[k];
        if (o >= wasCount) continue;
        for (u32 i = 0; i < at; ++i) {
            if ((i < roots) != (o < wasRoots) || items[i].id != was[o].id || items[i].childCount != was[o].childCount || !StrIsEqual(items[i].label, was[o].label)) continue;
            if (!Prog_MenuIsExpanded(state, i)) state->menu.expanded[state->menu.expandedCount++] = i;
            break;
        }
    }
}

function u32 Prog_MenuVisible(const P_ContextMenu *menu, u32 first, u32 count, String filter, u32 *out)
{
    u32 result = 0;
    for (u32 i = first; i < first + count && i < menu->count; ++i) {
        const P_MenuItem *item = &menu->items[i];
        if (filter.length) {
            if (!item->separator && Prog_ContainsFolded(item->label, filter)) out[result++] = i;
        } else if (item->separator) {
            if (result && !menu->items[out[result - 1]].separator) out[result++] = i;
        } else if (item->label.length) {
            out[result++] = i;
        }
    }
    while (result && menu->items[out[result - 1]].separator) --result;
    return result;
}

// What the system menu's search narrows `level` to; only its top level is searched, and Lantern's own menus are not.
function String Prog_MenuFilter(const Prog_State *state, u32 level)
{
    return level == 0 && !state->menu.commands ? Prog_EditText(&state->menu.search) : (String){0};
}

// With inline submenus, the line that sets an open submenu's items off from those around it, which is no item of the menu.
#define Prog_MenuLine (UINT32_MAX - 1)
global const P_MenuItem Prog_MenuLineItem = { .separator = true };

function const P_MenuItem *Prog_MenuItemAt(const Prog_State *state, u32 index)
{
    return index == Prog_MenuLine ? &Prog_MenuLineItem : &state->menu.content.items[index];
}

// Whether the menu shows its submenus inside it; a search lists its top level alone.
function b32 Prog_MenuInline(const Prog_State *state)
{
    return state->options.menuInline && !Prog_MenuFilter(state, 0).length;
}

// The items of `first`..`count` and, under each open submenu, its own, `depth` deep, with a line before and after them where none is already.
function u32 Prog__MenuFlatten(const Prog_State *state, u32 first, u32 count, u8 depth, u32 *out, u8 *depths, u32 at)
{
    Scratch scratch = GetScratch();
    u32 *level = ArenaPushArray(scratch.arena, Max(count, 1u), u32);
    u32 shown = Prog_MenuVisible(&state->menu.content, first, count, (String){0}, level);
    for (u32 i = 0; i < shown; ++i) {
        const P_MenuItem *item = &state->menu.content.items[level[i]];
        depths[at] = depth;
        out[at++] = level[i];
        if (!item->childCount || !Prog_MenuIsExpanded(state, level[i]) || depth >= 8) continue;
        u32 start = at;
        depths[at] = (u8)(depth + 1);
        out[at++] = Prog_MenuLine;
        at = Prog__MenuFlatten(state, item->firstChild, item->childCount, (u8)(depth + 1), out, depths, at);
        // An empty submenu shows no lines; nor does one last in the menu, or with a line of the menu's own after it, close with one of its own.
        if (at == start + 1) { --at; continue; }
        b32 lineAfter = i + 1 < shown && state->menu.content.items[level[i + 1]].separator;
        if (i + 1 < shown && !lineAfter) {
            depths[at] = (u8)(depth + 1);
            out[at++] = Prog_MenuLine;
        }
    }
    ReleaseScratch(scratch);
    return at;
}

// The rows of an inline menu, its items and the open submenus' under them, into `out` with how deep each is in `depths`; both hold at least
// Prog_MenuInlineRoom entries. Returns how many.
function u32 Prog_MenuInlineRoom(const Prog_State *state) { return state->menu.content.count + 2 * state->menu.expandedCount + 2; }
function u32 Prog_MenuInlineVisible(const Prog_State *state, u32 *out, u8 *depths)
{
    return Prog__MenuFlatten(state, 0, state->menu.content.rootCount, 0, out, depths, 0);
}

// The item whose submenu holds `index`, or UINT32_MAX for one of the top level.
function u32 Prog_MenuOwner(const Prog_State *state, u32 index)
{
    if (index < state->menu.content.rootCount || index >= state->menu.content.count) return UINT32_MAX;
    for (u32 j = 0; j < state->menu.content.count; ++j) {
        const P_MenuItem *item = &state->menu.content.items[j];
        if (item->childCount && index >= item->firstChild && index < item->firstChild + item->childCount) return j;
    }
    return UINT32_MAX;
}

// Opens the submenu of `index` inside the menu, or closes it with those open inside it, which would otherwise show again with it all at once.
function void Prog_MenuToggleExpanded(Prog_State *state, u32 index)
{
    if (index >= state->menu.content.count || !state->menu.content.items[index].childCount) return;
    if (!Prog_MenuIsExpanded(state, index)) {
        if (state->menu.expandedCount < CArrayCount(state->menu.expanded)) state->menu.expanded[state->menu.expandedCount++] = index;
        return;
    }
    u32 kept = 0;
    for (u32 i = 0; i < state->menu.expandedCount; ++i) {
        u32 open = state->menu.expanded[i];
        b32 inside = false;
        for (u32 up = open, steps = 0; up != UINT32_MAX && !inside && steps <= 8; up = Prog_MenuOwner(state, up), ++steps) inside = up == index;
        if (!inside) state->menu.expanded[kept++] = open;
    }
    state->menu.expandedCount = kept;
}

// The level the keyboard moves in: the deepest open one.
function void Prog__MenuLevel(const Prog_State *state, u32 *first, u32 *count)
{
    *first = 0;
    *count = state->menu.content.rootCount;
    if (state->menu.depth) {
        const P_MenuItem *parent = &state->menu.content.items[state->menu.path[state->menu.depth - 1]];
        *first = parent->firstChild;
        *count = parent->childCount;
    }
}

function void Prog_MenuMove(Prog_State *state, i32 step)
{
    u32 first = 0, count = 0;
    Prog__MenuLevel(state, &first, &count);
    Scratch scratch = GetScratch();
    // Inline, the keyboard moves through the open submenus' items too.
    b32 flat = Prog_MenuInline(state);
    u32 room = flat ? Prog_MenuInlineRoom(state) : Max(count, 1u);
    u32 *visible = ArenaPushArray(scratch.arena, room, u32);
    u8 *depths = ArenaPushArray(scratch.arena, room, u8);
    u32 shown = flat ? Prog_MenuInlineVisible(state, visible, depths) : Prog_MenuVisible(&state->menu.content, first, count, Prog_MenuFilter(state, state->menu.depth), visible);
    i64 at = -1;
    for (u32 i = 0; i < shown; ++i) if (visible[i] == state->menu.highlight) at = i;
    for (u32 tries = 0; tries < shown; ++tries) {
        at = at < 0 ? (step > 0 ? 0 : (i64)shown - 1) : (at + step + (i64)shown) % (i64)shown;
        const P_MenuItem *item = Prog_MenuItemAt(state, visible[at]);
        if (!item->separator && (!item->disabled || item->childCount)) {
            state->menu.highlight = visible[at];
            state->menu.reveal = true;
            break;
        }
    }
    ReleaseScratch(scratch);
}

function void Prog_MenuEnter(Prog_State *state)
{
    if (state->menu.highlight >= state->menu.content.count || state->menu.depth >= CArrayCount(state->menu.path)) return;
    state->menu.path[state->menu.depth++] = state->menu.highlight;
    state->menu.highlight = UINT32_MAX;
    Prog_MenuMove(state, 1);
}

// Shell menus and drags take items of one folder.
// In an expanded listing that is the folder of the first row; rows in other folders are dropped from `rows`.
// Fills `names` with the rows' names inside that folder and returns its path.
function String Prog_RowsFolder(Prog_State *state, Arena *arena, u64 *rows, u64 *count, String *names)
{
    // This PC's drives are named by their paths, which their menus take whole.
    if (StrIsEqual(state->tab.directory.path, Prog_ThisPC)) {
        for (u64 i = 0; i < *count; ++i) names[i] = state->tab.directory.entries[rows[i]].file.name;
        return (String){0};
    }
    String parent = *count ? Prog_EntryParent(state->tab.directory.entries[rows[0]].file.name) : (String){0};
    u64 kept = 0;
    for (u64 i = 0; i < *count; ++i) {
        String name = state->tab.directory.entries[rows[i]].file.name;
        if (!StrIsEqual(Prog_EntryParent(name), parent)) continue;
        rows[kept] = rows[i];
        names[kept++] = Prog_EntryLeaf(name);
    }
    *count = kept;
    return parent.length ? Prog_JoinPath(arena, state->tab.directory.path, parent) : state->tab.directory.path;
}

// The quick actions' names in menus.quick.order, and their commands, which label them.
global const String Prog_QuickActionNames[Prog_QuickAction_Count] = { SInit("cut"), SInit("copy"), SInit("rename"), SInit("delete") };
global const Prog_CommandKind Prog_QuickActionCommands[Prog_QuickAction_Count] = { Prog_CommandKind_CutSelection, Prog_CommandKind_CopySelection, Prog_CommandKind_Rename,
                                                                                   Prog_CommandKind_Trash };

// Whether the quick actions' row shows all its buttons in their first order.
function b32 Prog_QuickActionsDefault(const Prog_State *state)
{
    b32 result = state->options.quickCount == Prog_QuickAction_Count;
    for (u32 k = 0; result && k < state->options.quickCount; ++k) result = state->options.quickOrder[k] == k;
    return result;
}

// Whether a system menu item does what one of the quick actions' row's buttons does, which it then leaves to the row: cut, copy, rename or
// delete, those the row shows.
function b32 Prog__QuickActionItem(const Prog_State *state, const P_MenuItem *item)
{
    b32 does[Prog_QuickAction_Count] = {
        StrIsEqual(item->verb, S("cut")) || item->action == P_MenuAction_Cut || (item->action == P_MenuAction_Command && item->id == Prog_CommandKind_CutSelection),
        StrIsEqual(item->verb, S("copy")) || item->action == P_MenuAction_Copy || (item->action == P_MenuAction_Command && item->id == Prog_CommandKind_CopySelection),
        StrIsEqual(item->verb, S("rename")) || (item->action == P_MenuAction_Command && item->id == Prog_CommandKind_Rename),
        // Deleting for good, which the button does not, keeps its item.
        StrIsEqual(item->verb, S("delete")) || item->action == P_MenuAction_Trash || (item->action == P_MenuAction_Command && item->id == Prog_CommandKind_Trash),
    };
    for (u32 k = 0; k < state->options.quickCount; ++k) {
        if (does[state->options.quickOrder[k]]) return true;
    }
    return false;
}

// Opens Lantern's own menu of `items` with its corner at `at`.
function void Prog_OpenCommandMenu(Prog_State *state, const Prog_MenuCommand *items, u32 count, UI_Vec2 at)
{
    Prog_CloseMenu(state);
    if (!count) return;
    state->menu.content.items = ArenaPushArray(&state->menu.arena, count, P_MenuItem);
    state->menu.commands = ArenaPushArray(&state->menu.arena, count, Prog_MenuCommand);
    for (u32 i = 0; i < count; ++i) {
        Prog_MenuCommand item = items[i];
        item.label = StrCopy(&state->menu.arena, item.label.length ? item.label : Prog_CommandLabel(item.kind));
        item.mouse = StrCopy(&state->menu.arena, item.mouse);
        state->menu.commands[i] = item;
        state->menu.content.items[i] = (P_MenuItem){ .label = item.label, .id = i + 1, .separator = item.kind == Prog_CommandKind_None, .isDefault = (b8)(item.checked != 0),
                                             .disabled = item.disabled };
    }
    state->menu.content.count = state->menu.content.rootCount = count;
    state->menu.open = true;
    state->menu.at = at;
    state->menu.flips = false;
    state->menu.quick = false;
    // The keyboard starts on the first item.
    state->menu.highlight = UINT32_MAX;
    for (u32 i = 0; i < count && state->menu.highlight == UINT32_MAX; ++i) if (!state->menu.content.items[i].separator && !state->menu.content.items[i].disabled) state->menu.highlight = i;
}
