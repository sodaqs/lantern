// The keyboard in the sidebar.

// The row of the sidebar the keyboard is on, among those the last build laid out, or the one where it was once that row is gone; UINT32_MAX for none.
function u32 Prog__SidebarAt(const Prog_State *state)
{
    for (u32 i = 0; i < state->sidebar.stopCount; ++i) {
        const Prog_SidebarStop *stop = &state->sidebar.stops[i];
        if (stop->group == state->sidebar.atGroup && stop->title == state->sidebar.atTitle && (stop->title || StrIsEqual(stop->path, state->sidebar.atPath))) return i;
    }
    if (!state->sidebar.stopCount) return UINT32_MAX;
    if (state->sidebar.atGroup == UINT32_MAX) {
        for (u32 i = 0; i < state->sidebar.stopCount; ++i) if (!state->sidebar.stops[i].title) return i;
        return 0;
    }
    // Gone, as a bookmark removed: the row now in its place, or the one before it when that is still in its group, as after the last one.
    u32 at = Min(state->sidebar.atOrder, state->sidebar.stopCount - 1);
    if (at > 0 && state->sidebar.stops[at].group != state->sidebar.atGroup && state->sidebar.stops[at - 1].group == state->sidebar.atGroup && !state->sidebar.stops[at - 1].title) --at;
    return at;
}

// Puts the keyboard on the sidebar's row `at`.
function void Prog__SidebarHold(Prog_State *state, u32 at)
{
    if (at >= state->sidebar.stopCount) return;
    const Prog_SidebarStop *stop = &state->sidebar.stops[at];
    ArenaClear(&state->sidebar.atArena);
    state->sidebar.atGroup = stop->group;
    state->sidebar.atTitle = stop->title;
    state->sidebar.atPath = StrCopy(&state->sidebar.atArena, stop->path);
    state->sidebar.atOrder = at;
}

// Puts the keyboard on the sidebar's row `at`, scrolling it into sight.
function void Prog_SidebarGo(Prog_State *state, u32 at)
{
    if (at >= state->sidebar.stopCount) return;
    Prog__SidebarHold(state, at);
    state->sidebar.reveal = true;
}

// What Enter or Down in the filter's box asked for, once the build laid out what its text finds.
function void Prog__SidebarSettlePending(Prog_State *state)
{
    u8 pending = state->sidebar.pending;
    state->sidebar.pending = 0;
    if (!pending) return;
    u32 first = UINT32_MAX;
    for (u32 i = 0; i < state->sidebar.stopCount && first == UINT32_MAX; ++i) if (!state->sidebar.stops[i].title) first = i;
    if (pending == 1 && first != UINT32_MAX) {
        Prog_QueueCommand(state, Prog_CommandKind_SidebarOpen, state->sidebar.stops[first].group, 0, 0)->target = state->sidebar.stops[first].index;
        Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, 0);
        state->sidebar.keys = false;
    } else if (pending == 1) {
        Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterApply, 0, 0, 0);
    } else if (first != UINT32_MAX) {
        // With nothing found the keyboard stays in the box.
        state->sidebar.keys = true;
        state->sidebar.keysTime = PlatformNowMicroseconds();
        Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterApply, 0, 0, 0);
    }
}

// Moves what the sidebar's row `at` holds a place up or down among the rows of its kind: a group by its title, a bookmark, a place or a folder in a group of the user's past the one beside it that shows.
function void Prog__SidebarMoveRow(Prog_State *state, u32 at, b32 up, u64 order)
{
    const Prog_SidebarStop *stop = &state->sidebar.stops[at];
    if (stop->title) {
        u32 groups = Prog_SidebarGroupCount(state), n = groups;
        for (u32 k = 0; k < groups; ++k) if (Prog_SidebarGroupAt(state, k) == stop->group) n = k;
        if (n == groups || (up ? n == 0 : n + 1 >= groups)) return;
        Prog_QueueCommand(state, Prog_CommandKind_GroupMove, stop->group, 0, order)->target = up ? n - 1 : n + 2;
        state->sidebar.reveal = true;
        return;
    }
    b32 own = stop->group >= Prog_Group_Count && stop->group != Prog_Group_Tree;
    if (stop->group != Prog_Group_Bookmarks && stop->group != Prog_Group_Places && !own) return;
    u32 beside = up ? at - 1 : at + 1;
    if ((up && at == 0) || beside >= state->sidebar.stopCount || state->sidebar.stops[beside].title || state->sidebar.stops[beside].group != stop->group) return;
    u64 other = state->sidebar.stops[beside].index, before = up ? other : other + 1;
    if (stop->group == Prog_Group_Bookmarks) Prog_QueueCommand(state, Prog_CommandKind_BookmarkMove, stop->index, 0, order)->target = before;
    else if (stop->group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceMove, stop->index, 0, order)->target = before;
    else Prog_QueueCommand(state, Prog_CommandKind_GroupItemMove, stop->group, 0, order)->target = stop->index | (before << 32);
    state->sidebar.reveal = true;
}

// A key while the keyboard is in the sidebar; whether the sidebar used it, which keys that type are, for the filter their text starts.
function b32 Prog_SidebarKey(Prog_State *state, const PlatformEvent *event, u64 order)
{
    KeyMods mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
    b32 plain = !mods;
    // Focus Sidebar's own hotkey goes on to it, to hand the keyboard back.
    const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, mods);
    if (hotkey && hotkey->command == Prog_CommandKind_FocusSidebar) return false;
    // Escape hands the keyboard back and clears the filter too; Tab only hands it back.
    if (event->key == Key_Escape || (event->key == Key_Tab && plain)) {
        if (event->key == Key_Escape && state->sidebar.filter.length) Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, order);
        state->sidebar.keys = false;
        return true;
    }
    u32 count = state->sidebar.stopCount, at = Prog__SidebarAt(state);
    // With no rows, the keys that would act on one do nothing rather than reach the list.
    if (at == UINT32_MAX) {
        Key key = event->key;
        return key == Key_Up || key == Key_Down || key == Key_Left || key == Key_Right || key == Key_Home || key == Key_End || key == Key_PageUp ||
               key == Key_PageDown || key == Key_Enter || key == Key_Delete || key == Key_F2 || key == Key_ContextMenu || Prog_TypesInBox(event->key, event->mods);
    }
    const Prog_SidebarStop *stop = &state->sidebar.stops[at];
    b32 own = stop->group >= Prog_Group_Count && stop->group != Prog_Group_Tree;
    b32 treeOpen = stop->node < state->sidebar.treeNodes.header.count && state->sidebar.treeNodes.v[stop->node].open;
    Key key = event->key;
    // The list's own hotkeys that move its cursor move through the sidebar too, as Ctrl+J and Ctrl+K; keys that type filter it instead.
    if (hotkey && !Prog_TypesInBox(event->key, event->mods)) {
        Prog_CommandKind kind = (Prog_CommandKind)hotkey->command;
        Key as = kind == Prog_CommandKind_ScrollSelectPrev || kind == Prog_CommandKind_ScrollMoveCursorPrev ? Key_Up
               : kind == Prog_CommandKind_ScrollSelectNext || kind == Prog_CommandKind_ScrollMoveCursorNext ? Key_Down
               : kind == Prog_CommandKind_ScrollSelectLeft || kind == Prog_CommandKind_ScrollMoveCursorLeft ? Key_Left
               : kind == Prog_CommandKind_ScrollSelectRight || kind == Prog_CommandKind_ScrollMoveCursorRight ? Key_Right
               : kind == Prog_CommandKind_ScrollSelectFirst ? Key_Home : kind == Prog_CommandKind_ScrollSelectLast ? Key_End
               : kind == Prog_CommandKind_ScrollScrollSelectUp ? Key_PageUp : kind == Prog_CommandKind_ScrollScrollSelectDown ? Key_PageDown : Key_None;
        if (as != Key_None) {
            key = as;
            mods = 0;
            plain = true;
        }
    }
    if (mods == KeyMod_Alt && (key == Key_Up || key == Key_Down)) {
        Prog__SidebarMoveRow(state, at, key == Key_Up, order);
        return true;
    }
    if (plain && (key == Key_Up || key == Key_Down || key == Key_Home || key == Key_End || key == Key_PageUp || key == Key_PageDown)) {
        f32 tall = MaxF32(1, stop->rect.y1 - stop->rect.y0);
        u32 page = Max((u32)((state->sidebar.rect.y1 - state->sidebar.rect.y0) / tall), 2u) - 1;
        u32 to = key == Key_Up ? (at ? at - 1 : 0) : key == Key_Down ? Min(at + 1, count - 1) : key == Key_Home ? 0 : key == Key_End ? count - 1
               : key == Key_PageUp ? (at > page ? at - page : 0) : Min(at + page, count - 1);
        Prog_SidebarGo(state, to);
        return true;
    }
    // Left folds what is open and otherwise goes up to the row it is under; Right unfolds what is shut and otherwise goes into it.
    if (plain && key == Key_Left) {
        if (stop->title && Prog_GroupShown(state, (Prog_Group)stop->group)) Prog_QueueCommand(state, Prog_CommandKind_ToggleGroup, stop->group, 0, order);
        else if (!stop->title && treeOpen) Prog_QueueCommand(state, Prog_CommandKind_SidebarTreeToggle, stop->node, 0, order);
        else for (u32 i = at; i-- > 0;) if (state->sidebar.stops[i].depth < stop->depth) { Prog_SidebarGo(state, i); break; }
        return true;
    }
    if (plain && key == Key_Right) {
        if (stop->title && !Prog_GroupShown(state, (Prog_Group)stop->group)) Prog_QueueCommand(state, Prog_CommandKind_ToggleGroup, stop->group, 0, order);
        else if (!stop->title && stop->node < state->sidebar.treeNodes.header.count && !treeOpen) Prog_QueueCommand(state, Prog_CommandKind_SidebarTreeToggle, stop->node, 0, order);
        else if (at + 1 < count && state->sidebar.stops[at + 1].depth > stop->depth) Prog_SidebarGo(state, at + 1);
        return true;
    }
    // Enter opens the folder and hands the keyboard to its list; Ctrl+Enter opens it in a new tab and stays.
    if (key == Key_Enter && (plain || mods == KeyMod_Control)) {
        if (event->isRepeat) return true;
        if (stop->title) {
            Prog_QueueCommand(state, Prog_CommandKind_ToggleGroup, stop->group, 0, order);
        } else {
            Prog_QueueCommand(state, plain ? Prog_CommandKind_SidebarOpen : Prog_CommandKind_SidebarOpenInTab, stop->group, 0, order)->target = stop->index;
            if (plain) state->sidebar.keys = false;
        }
        return true;
    }
    // Delete takes a bookmark or a folder out of a group of the user's, and hides a place, as their buttons do.
    if (plain && key == Key_Delete && !stop->title) {
        if (stop->group == Prog_Group_Bookmarks) Prog_QueueCommand(state, Prog_CommandKind_RemoveBookmark, stop->index, 0, order);
        else if (stop->group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceHiddenToggle, stop->index, 0, order);
        else if (own) Prog_QueueCommand(state, Prog_CommandKind_GroupItemRemove, stop->group, 0, order)->target = stop->index;
        return true;
    }
    if (plain && key == Key_F2) {
        if (stop->title && own) Prog_QueueCommand(state, Prog_CommandKind_GroupRename, stop->group, 0, order);
        else if (!stop->title) Prog_QueueCommand(state, Prog_CommandKind_SidebarRename, stop->group, 0, order)->target = stop->index;
        return true;
    }
    // The menu key or Shift+F10 opens the row's menu under it.
    if ((plain && key == Key_ContextMenu) || (mods == KeyMod_Shift && key == Key_F10)) {
        Prog_Command *command = Prog_QueueCommand(state, stop->title ? Prog_CommandKind_GroupMenu : Prog_CommandKind_SidebarMenu, stop->group, 0, order);
        command->target = stop->index;
        command->at = (UI_Vec2){ stop->rect.x0 + (stop->rect.y1 - stop->rect.y0), stop->rect.y1 };
        command->above = stop->rect.y0;
        return true;
    }
    return Prog_TypesInBox(event->key, event->mods);
}

// The Quick Access filter's box takes the keyboard: typing finds sidebar items, Enter opens the first, and Escape clears it.
// A press anywhere else hands the keyboard back and goes on.
function b32 Prog__SidebarFilterInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->sidebar.filtering) return false;
    if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->sidebar.filterRect, (UI_Vec2){ event->x, event->y })) {
        state->sidebar.filtering = false;
    } else if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->sidebar.filter, event->codepoint);
        return true;
    } else if (event->kind == PlatformEventKind_KeyDown) {
        if (event->key == Key_Escape) {
            // An Enter or Down just before it, still waiting on the build, goes too.
            state->sidebar.pending = 0;
            Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, order);
            state->swallowText = true;
            return true;
        }
        // Enter opens the first folder it found and clears it, the keyboard going back to the list; with nothing found it only keeps it.
        // What it finds is known once the build lays out what is typed by then, which may be more than the last build had.
        if (event->key == Key_Enter) {
            if (event->isRepeat) return true;
            if (state->sidebar.filter.length) state->sidebar.pending = 1;
            else Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterApply, 0, 0, order);
            return true;
        }
        // Down or Up, or the list's own keys for them such as Ctrl+J and Ctrl+K, go from the box to what it found, with the keyboard in the sidebar.
        b32 plainArrow = (event->key == Key_Down || event->key == Key_Up) && !(event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
        if (plainArrow || Prog_ListCursorKey(state, event)) {
            state->sidebar.pending = 2;
            return true;
        }
        // Other hotkeys still reach the browser.
        if (Prog_EditKey(state, &state->sidebar.filter, event) || Prog_TypesInBox(event->key, event->mods)) return true;
    }
    return false;
}

// The keyboard in the sidebar: the arrows go through its rows, Left and Right fold and unfold, Enter opens, Alt with Up or Down moves what it is on among the others, and typing filters it.
// Escape, Tab, Focus Sidebar again or a press outside it hand the keyboard back to the list.
// A box or popup that takes the keyboard after the sidebar's turn takes it from the sidebar.
function b32 Prog_SidebarInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    // Ctrl+F over the Settings screen goes to its box.
    if (state->browser.settingsTab.shown && event->kind == PlatformEventKind_KeyDown && event->key == Key_F && event->mods == KeyMod_Control) state->sidebar.filtering = state->sidebar.keys = false;
    if (Prog__SidebarFilterInput(state, event, order)) return true;
    if (state->sidebar.keys && (state->panel.filtering || state->preview.filtering || state->files.renaming || state->browser.filesOpen || state->files.confirmingDelete)) state->sidebar.keys = false;
    if (!state->sidebar.keys || state->menu.open) return false;
    if (state->sidebar.hidden || state->sidebar.uiHidden) {
        state->sidebar.keys = false;
    } else if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->sidebar.rect, (UI_Vec2){ event->x, event->y })) {
        state->sidebar.keys = false;
    } else if (event->kind == PlatformEventKind_Text) {
        // Typing goes into the filter's box, which then has the keyboard.
        if (!state->sidebar.filtering) state->sidebar.filterBefore = state->sidebar.filter;
        state->sidebar.filtering = true;
        state->sidebar.keys = false;
        Prog_EditInsert(&state->sidebar.filter, event->codepoint);
        return true;
    } else if (event->kind == PlatformEventKind_KeyDown && Prog_SidebarKey(state, event, order)) {
        return true;
    }
    return false;
}
