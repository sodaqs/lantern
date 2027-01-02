// What the commands of the context menus, the program's menus and the menu editor do.

function void Prog_OnPlaceMenu(Prog_State *state, const Prog_Command *command)
{
    // A Miller column's item, or a sidebar place: the menu of the item itself, acting on it rather than on the list's selection.
    b32 miller = command->kind == Prog_CommandKind_MillerMenu;
    u64 places = state->sidebar.drives.header.count + state->sidebar.shares.header.count;
    if (!miller && command->row == Prog_Group_Storage && command->target >= places) {
        Prog_Command menu = *command;
        menu.kind = Prog_CommandKind_ServerMenu;
        menu.row = command->target - places;
        if (menu.at.x == 0 && menu.at.y == 0) menu.at = state->ui.mouse;
        Prog_OpenProgramMenu(state, &menu);
        return;
    }
    const Prog_MillerColumn *column = miller && state->panel.millerColumns && command->target < Prog_MillerSlots ? &state->panel.millerColumns->v[command->target] : NULL;
    String path = !miller ? Prog_SidebarPath(state, (Prog_Group)command->row, command->target)
                : column && command->row < column->count ? Prog_JoinPath(&state->frameArena, column->path, column->items[command->row].file.name) : (String){0};
    b32 file = column && command->row < column->count && column->items[command->row].file.kind != P_FileKind_Directory;
    if (!path.length) return;
    Prog_CloseMenu(state);
    state->menu.target = StrCopy(&state->menu.arena, path);
    state->menu.miller = (b8)miller;
    b32 renamable = !miller && Prog_SidebarRenamable((Prog_Group)command->row, path) && !Prog_PinnedRow(state, (Prog_Group)command->row, command->target);
    state->menu.sidebar = renamable ? (u32)command->row + 1 : 0;
    state->menu.sidebarIndex = command->target;
    String folder = {0}, name = {0};
    if (!Prog_PathMenuArgs(path, &folder, &name)) {
        Prog_CloseMenu(state);
        return;
    }
    state->menu.open = P_ContextMenuOpen(&state->menu.arena, folder, &name, 1, &state->menu.content);
    Prog_TranslateOwnItems(state);
    if (!state->menu.open) {
        Prog_CloseMenu(state);
        return;
    }
    Prog_MenuDropRepeats(state);
    // The bin's menu starts with emptying it, while it holds anything.
    if (P_IsTrashFolder(path) && P_TrashHasItems()) {
        Prog_MenuPrepend(state, (P_MenuItem){ .label = StrFormat(&state->menu.arena, TrF("Empty %S"), Prog_PathName(state, path)), .action = P_MenuAction_EmptyTrash }, path);
    }
    Prog_MenuAddGroups(state, !file && !StrIsEqual(path, Prog_ThisPC) && !P_IsTrashFolder(path));
    // Lantern's own cut, copy, duplicate and delete act on the list's selection, so for a sidebar folder they are shown disabled,
    // and its rename, which edits its row, is left out where it does not rename; a Miller column's item is renamed in its folder's list.
    // That is done before the pins order the menu, whose items a pin's toggle orders again, so that it keeps them.
    for (u32 i = 0; i < state->menu.content.count; ++i) {
        P_MenuItem *item = &state->menu.content.items[i];
        if (StrIsEqual(item->verb, S("rename")) && !miller && !renamable) item->label = (String){0};
        b32 selection = StrIsEqual(item->verb, S("cut")) || StrIsEqual(item->verb, S("copy")) || StrIsEqual(item->verb, S("delete")) ||
                        item->action == P_MenuAction_Cut || item->action == P_MenuAction_Copy || item->action == P_MenuAction_Duplicate ||
                        item->action == P_MenuAction_Trash || item->action == P_MenuAction_Delete;
        if (selection) item->disabled = true;
    }
    Prog_ApplyMenuPins(state);
    state->menu.at = command->at.x != 0 || command->at.y != 0 ? command->at : state->ui.mouse;
    state->menu.flips = true;
    state->menu.above = command->above > 0 ? command->above : state->menu.at.y;
    state->menu.quick = false;
    state->menu.highlight = UINT32_MAX;
    Prog_MenuMove(state, 1);
}

function void Prog_OnContextMenu(Prog_State *state, const Prog_Command *command) { Prog_OpenMenu(state, command); }
function void Prog_OnContextMenuInvoke(Prog_State *state, const Prog_Command *command) { Prog_InvokeMenu(state, (u32)command->row); }
function void Prog_OnContextMenuClose(Prog_State *state, const Prog_Command *command) { Prog_CloseMenu(state); }

function void Prog_OnContextMenuExpand(Prog_State *state, const Prog_Command *command)
{
    if (state->menu.open && command->row < state->menu.content.count) {
        Prog_MenuToggleExpanded(state, (u32)command->row);
        state->menu.highlight = (u32)command->row;
    }
}

function void Prog_OnMenuEditOpen(Prog_State *state, const Prog_Command *command)
{
    // The top level of the menu as the system gave it, each label once, then in the order the editor keeps.
    if (!state->menu.open || state->menu.commands) return;
    P_ContextMenu base = state->menu.base.items ? state->menu.base : state->menu.content;
    ArenaClear(&state->menu.editArena);
    state->menu.editLabels = state->menu.editSystem = (ArrayStr){0};
    state->menu.editSubs = ArenaPushArray(&state->menu.editArena, base.rootCount + 1, b8);
    state->menu.editIcons = ArenaPushArray(&state->menu.editArena, base.rootCount + 1, P_Image);
    for (u32 i = 0; i < base.rootCount; ++i) {
        const P_MenuItem *item = &base.items[i];
        if (item->separator || !item->label.length || Prog_ListPlace(&state->menu.editSystem, item->label) >= 0) continue;
        state->menu.editSubs[state->menu.editSystem.header.count] = item->childCount != 0;
        // The icon outlives the menu, which closes as the editor opens.
        if (item->icon.pixels) {
            P_Image *icon = &state->menu.editIcons[state->menu.editSystem.header.count];
            u64 size = (u64)item->icon.width * (u64)item->icon.height;
            *icon = (P_Image){ ArenaPushArrayNoZero(&state->menu.editArena, size, u32), item->icon.width, item->icon.height };
            MemCopy(icon->pixels, item->icon.pixels, size * sizeof(u32));
        }
        ArrayPush(&state->menu.editArena, state->menu.editSystem, StrCopy(&state->menu.editArena, item->label));
    }
    u64 total = state->menu.editSystem.header.count;
    String *ordered = ArenaPushArray(&state->frameArena, total + 1, String);
    b8 *subs = ArenaPushArray(&state->frameArena, total + 1, b8);
    u64 at = 0;
    for (u64 o = 0; o < state->menu.order.header.count; ++o) {
        i64 found = Prog_ListPlace(&state->menu.editSystem, state->menu.order.v[o]);
        if (found >= 0 && Prog_ListPlace(&(ArrayStr){ .header.count = at, .v = ordered }, state->menu.order.v[o]) < 0) subs[at] = state->menu.editSubs[found], ordered[at++] = state->menu.editSystem.v[found];
    }
    for (u64 i = 0; i < total; ++i) {
        if (Prog_ListPlace(&(ArrayStr){ .header.count = at, .v = ordered }, state->menu.editSystem.v[i]) < 0) subs[at] = state->menu.editSubs[i], ordered[at++] = state->menu.editSystem.v[i];
    }
    for (u64 i = 0; i < at; ++i) {
        ArrayPush(&state->menu.editArena, state->menu.editLabels, ordered[i]);
        state->menu.editSubs[i] = subs[i];
    }
    state->menu.editAt = state->menu.rects[0];
    state->menu.editDrag = 0;
    Prog_CloseMenu(state);
    state->menu.editing = at != 0;
}

function void Prog_OnMenuEditClose(Prog_State *state, const Prog_Command *command) { state->menu.editing = false, state->menu.editDrag = 0; }

function void Prog_OnMenuEditToggle(Prog_State *state, const Prog_Command *command)
{
    if (!state->menu.editing || command->row >= state->menu.editLabels.header.count) return;
    String label = state->menu.editLabels.v[command->row];
    String *hidden = ArenaPushArray(&state->frameArena, state->menu.hidden.header.count + 1, String);
    u64 count = 0;
    b32 was = Prog_ListPlace(&state->menu.hidden, label) >= 0;
    for (u64 i = 0; i < state->menu.hidden.header.count; ++i) if (!StrIsEqual(state->menu.hidden.v[i], label)) hidden[count++] = state->menu.hidden.v[i];
    if (!was) hidden[count++] = label;
    Prog_SetList(&state->menu.hiddenArena, &state->menu.hidden, hidden, count);
    Prog_SaveList(state, Prog_MenuHiddenFile, state->menu.hidden);
}

function void Prog_OnMenuEditQuick(Prog_State *state, const Prog_Command *command)
{
    // Hides a shown quick action (row, its place) or shows a hidden one (row, the action) at the end; or moves the shown one at
    // `row` to before the one at `target`.
    u8 order[Prog_QuickAction_Count];
    u32 count = state->options.quickCount;
    MemCopy(order, state->options.quickOrder, sizeof(order));
    if (command->kind == Prog_CommandKind_MenuEditQuickMove) {
        u32 from = (u32)command->row, to = (u32)Min(command->target, (u64)count);
        if (from >= count || to == from || to == from + 1) return;
        u8 moved = order[from];
        if (to > from) { MemMove(&order[from], &order[from + 1], to - from - 1); order[to - 1] = moved; }
        else           { MemMove(&order[to + 1], &order[to], from - to); order[to] = moved; }
    } else if (command->target) {
        if (command->row >= count) return;
        MemMove(&order[command->row], &order[command->row + 1], count - command->row - 1);
        --count;
    } else {
        b32 shown = false;
        for (u32 k = 0; k < count; ++k) shown |= order[k] == command->row;
        if (shown || command->row >= Prog_QuickAction_Count) return;
        order[count++] = (u8)command->row;
    }
    StrBuilder text = {0};
    for (u32 k = 0; k < count; ++k) {
        if (k) StrBuildCStr(&state->frameArena, &text, ", ");
        StrBuildStr(&state->frameArena, &text, Prog_QuickActionNames[order[k]]);
    }
    Prog_WriteSetting(state, S("menus.quick.order"), text.buffer);
}

function void Prog_OnMenuEditMove(Prog_State *state, const Prog_Command *command)
{
    u64 total = state->menu.editLabels.header.count, from = command->row, to = Min(command->target, total);
    if (!state->menu.editing || from >= total || to == from || to == from + 1) return;
    String label = state->menu.editLabels.v[from];
    b8 sub = state->menu.editSubs[from];
    if (to > from) --to;
    for (u64 i = from; i + 1 < total; ++i) state->menu.editLabels.v[i] = state->menu.editLabels.v[i + 1], state->menu.editSubs[i] = state->menu.editSubs[i + 1];
    for (u64 i = total - 1; i > to; --i) state->menu.editLabels.v[i] = state->menu.editLabels.v[i - 1], state->menu.editSubs[i] = state->menu.editSubs[i - 1];
    state->menu.editLabels.v[to] = label, state->menu.editSubs[to] = sub;
    // The whole top level in its new order, which the items of other menus keep places around.
    Prog_SetList(&state->menu.orderArena, &state->menu.order, state->menu.editLabels.v, total);
    Prog_SaveList(state, Prog_MenuOrderFile, state->menu.order);
}

function void Prog_OnMenuEditReset(Prog_State *state, const Prog_Command *command)
{
    if (!state->menu.editing) return;
    Prog_SetList(&state->menu.hiddenArena, &state->menu.hidden, NULL, 0);
    Prog_SetList(&state->menu.orderArena, &state->menu.order, NULL, 0);
    Prog_SaveList(state, Prog_MenuHiddenFile, state->menu.hidden);
    Prog_SaveList(state, Prog_MenuOrderFile, state->menu.order);
    if (!Prog_QuickActionsDefault(state)) Prog_WriteSetting(state, S("menus.quick.order"), S("cut, copy, rename, delete"));
    // The list in the system's order; its submenus' marks follow the labels.
    u64 total = state->menu.editSystem.header.count;
    b8 *subs = ArenaPushArray(&state->frameArena, total + 1, b8);
    for (u64 i = 0; i < total; ++i) {
        i64 was = Prog_ListPlace(&state->menu.editLabels, state->menu.editSystem.v[i]);
        subs[i] = was >= 0 ? state->menu.editSubs[was] : false;
    }
    for (u64 i = 0; i < total; ++i) state->menu.editLabels.v[i] = state->menu.editSystem.v[i], state->menu.editSubs[i] = subs[i];
}

function void Prog_OnMenuPinToggle(Prog_State *state, const Prog_Command *command)
{
    if (state->menu.open && command->row < state->menu.content.count) {
        String label = StrCopy(&state->frameArena, state->menu.content.items[command->row].label);
        String *pins = ArenaPushArray(&state->frameArena, state->menu.pins.header.count + 1, String);
        u64 count = 0;
        b32 was = Prog_MenuPinned(state, label);
        for (u64 i = 0; i < state->menu.pins.header.count; ++i) if (!StrIsEqual(state->menu.pins.v[i], label)) pins[count++] = state->menu.pins.v[i];
        if (!was) pins[count++] = label;
        Prog_SetList(&state->menu.pinArena, &state->menu.pins, pins, count);
        Prog_SaveList(state, Prog_MenuPinsFile, state->menu.pins);
        // The menu takes its new order at once, the item sliding to its place, and nothing is highlighted until the pointer moves.
        state->menu.moved = StrCopy(&state->menu.arena, label);
        Prog_ApplyMenuPins(state);
        state->menu.highlight = UINT32_MAX;
        state->menu.depth = 0;
    }
}

function void Prog_OnProgramMenu(Prog_State *state, const Prog_Command *command)
{
    // From a hotkey they open where their button or tab would open them, the path's for the shown folder.
    Prog_Command menu = *command;
    if (menu.at.x == 0 && menu.at.y == 0 && menu.kind != Prog_CommandKind_PanelMenu) {
        menu.at = menu.kind == Prog_CommandKind_TabMenu ? state->browser.tabMenuAt : menu.kind == Prog_CommandKind_PathMenu ? state->browser.pathMenuAt : state->browser.hotkeyMenuAt;
        if (menu.kind != Prog_CommandKind_TabMenu && menu.kind != Prog_CommandKind_PathMenu) menu.atRight = state->browser.hotkeyMenuRight;
        if (menu.kind == Prog_CommandKind_PathMenu) Prog_CrumbsPath(state, &menu.row);
    }
    Prog_OpenProgramMenu(state, &menu);
}
