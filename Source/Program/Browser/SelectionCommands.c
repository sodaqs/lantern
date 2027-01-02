// What the commands that focus and select the items of a list do.

function void Prog_OnSelectRow(Prog_State *state, const Prog_Command *command)
{
    if (!state->panel.loading) {
        Prog_SelectRow(state, command->row, command->mods);
        // Ctrl+double-click opens the item in a new tab instead.
        if (command->pressCount == 2 && (command->mods & KeyMod_Control)) Prog_OpenInTabs(state, command->row);
        else if (command->pressCount == 2) Prog_OpenRow(state, command->row);
    }
}

function void Prog_OnToggleCursorSelection(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading || !state->tab.hasFocus || state->tab.focusedRow >= state->tab.directory.count) return;
    Prog_Entry *entry = &state->tab.directory.entries[state->tab.focusedRow];
    entry->selected = !entry->selected;
    state->tab.selectedCount = entry->selected ? state->tab.selectedCount + 1 : state->tab.selectedCount - 1;
    state->tab.anchorRow = state->tab.focusedRow;
    state->tab.hasAnchor = true;
}

function void Prog_OnCalcDirsContents(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading) return;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        Prog_Entry *entry = &state->tab.directory.entries[i];
        b32 wanted = state->tab.selectedCount ? entry->selected : state->tab.hasFocus && i == state->tab.focusedRow;
        if (wanted && entry->file.kind == P_FileKind_Directory && !entry->drive) entry->remeasure = true;
    }
    Prog_MeasureFolders(state);
}

function void Prog_OnMarqueeStart(Prog_State *state, const Prog_Command *command)
{
    state->panel.marqueeAdds = command->mods & (KeyMod_Control | KeyMod_Shift);
    for (u64 i = 0; i < state->tab.directory.count; ++i) state->tab.directory.entries[i].marqueeBase = state->tab.directory.entries[i].selected;
}

function void Prog_OnMarqueeSelect(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading) return;
    b32 toggles = (state->panel.marqueeAdds & KeyMod_Control) != 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        Prog_Entry *entry = &state->tab.directory.entries[i];
        entry->selected = state->panel.marqueeAdds && entry->marqueeBase;
    }
    // Items whose box the selection box touches, found from the grid of the last layout.
    R_Rect box = state->panel.marqueeBox, item = state->panel.gridItem;
    UI_Vec2 pitch = state->panel.gridPitch;
    u64 columns = Max(state->panel.gridColumns, (u64)1), first = UINT64_MAX, last = 0;
    // A grouped list's groups each start their lines under their heading; one without groups is a single group without one.
    Prog_ListGroup whole = { .count = state->tab.viewCount };
    const Prog_ListGroup *groups = state->tab.groupCount ? state->tab.groups : &whole;
    for (u32 g = 0; pitch.x > 0 && pitch.y > 0 && g < Max(state->tab.groupCount, 1u); ++g) {
        const Prog_ListGroup *group = &groups[g];
        f32 below = state->tab.groupCount ? group->top + state->panel.groupHeading : 0;
        u64 lines = (group->count + columns - 1) / columns;
        if (!lines) continue;
        u64 line0 = (u64)MaxF32(0, floorf((box.y0 - below - item.y1) / pitch.y)), line1 = Min(lines - 1, (u64)MaxF32(0, floorf((box.y1 - below - item.y0) / pitch.y)) + 1);
        for (u64 line = line0; line <= line1 && line < lines; ++line) {
            for (u64 column = 0; column < columns; ++column) {
                u64 at = group->start + line * columns + column;
                if (at >= group->start + group->count) break;
                f32 x = (f32)column * pitch.x, y = below + (f32)line * pitch.y;
                if (!(item.x0 + x < box.x1 && box.x0 < item.x1 + x && item.y0 + y < box.y1 && box.y0 < item.y1 + y)) continue;
                Prog_Entry *entry = &state->tab.directory.entries[state->tab.view[at]];
                entry->selected = toggles ? !entry->marqueeBase : true;
                first = Min(first, at);
                last = Max(last, at);
            }
        }
    }
    state->tab.selectedCount = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) state->tab.selectedCount += state->tab.directory.entries[i].selected != 0;
    // Focus follows the moving corner; the corner the box began at becomes the anchor for Shift.
    if (first != UINT64_MAX) {
        b32 down = command->pressCount != 0;
        state->tab.focusedRow = state->tab.view[down ? last : first];
        state->tab.anchorRow = state->tab.view[down ? first : last];
        state->tab.hasFocus = state->tab.hasAnchor = true;
    }
}

function void Prog_OnMillerSelect(Prog_State *state, const Prog_Command *command)
{
    Prog_MillerSelect(state, (u32)command->target, command->row, command->pressCount >= 2);
}

function void Prog_OnDeselectAll(Prog_State *state, const Prog_Command *command)
{
    for (u64 i = 0; i < state->tab.directory.count; ++i) state->tab.directory.entries[i].selected = false;
    state->tab.selectedCount = 0;
}

function void Prog_OnSelectAll(Prog_State *state, const Prog_Command *command)
{
    // All of the inspector's text, after a press on it.
    if (command->kind == Prog_CommandKind_SelectAll && state->preview.textFocus && state->preview.shown && !state->preview.hex && state->preview.text.length) {
        state->preview.anchor = 0;
        state->preview.caret = state->preview.text.length;
        return;
    }
    if (!state->panel.loading) {
        b32 select = command->kind == Prog_CommandKind_SelectAll || state->tab.selectedCount < state->tab.viewCount || !state->tab.viewCount;
        for (u64 i = 0; i < state->tab.viewCount; ++i) state->tab.directory.entries[state->tab.view[i]].selected = select;
        state->tab.selectedCount = select ? state->tab.viewCount : 0;
    }
}

function void Prog_OnMoveCursor(Prog_State *state, const Prog_Command *command)
{
    // Each command's way, and how it treats the selection, as a click with these modifiers would: Shift extends it, Ctrl moves the
    // file cursor alone. In Commands.txt's order, from ScrollSelectPrev.
    enum { Up, Down, Left, Right, First, Last, PageUp, PageDown };
    local_persist const struct { u8 way; KeyMods how; } moves[] = {
        { Up, 0 }, { Down, 0 }, { Left, 0 }, { Right, 0 }, { First, 0 }, { Last, 0 }, { PageUp, 0 }, { PageDown, 0 },
        { Up, KeyMod_Control }, { Down, KeyMod_Control }, { Left, KeyMod_Control }, { Right, KeyMod_Control },
        { Up, KeyMod_Shift }, { Down, KeyMod_Shift }, { Left, KeyMod_Shift }, { Right, KeyMod_Shift }, { First, KeyMod_Shift }, { Last, KeyMod_Shift },
        { PageUp, KeyMod_Shift }, { PageDown, KeyMod_Shift },
    };
    static_assert(CArrayCount(moves) == Prog_CommandKind_ScrollScrollExtendSelectDown - Prog_CommandKind_ScrollSelectPrev + 1, "a move for each command");
    u8 way = moves[command->kind - Prog_CommandKind_ScrollSelectPrev].way;
    KeyMods how = moves[command->kind - Prog_CommandKind_ScrollSelectPrev].how;
    // Miller columns go up to the parent with Left and into the focused folder with Right.
    if (state->panel.miller && !how && (way == Left || way == Right) && !state->panel.loading) {
        if (way == Left) {
            String up = Prog_UpPath(state->tab.directory.path);
            if (up.length) Prog_PassToDirectory(state, up);
        } else if (state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count) {
            const Prog_Entry *entry = &state->tab.directory.entries[state->tab.focusedRow];
            if (entry->file.kind == P_FileKind_Directory || Prog_PreviewsArchive(state, entry)) Prog_OpenRow(state, state->tab.focusedRow);
        }
        return;
    }
    // A tree's rows: Right unfolds the focused folder, or goes into its first item once it is open; Left folds it, or goes up to the
    // folder the item is in.
    if (state->tab.directory.tree && !how && (way == Left || way == Right) && !state->panel.loading && Max(state->panel.gridColumns, (u64)1) == 1) {
        if (!state->tab.hasFocus || state->tab.focusedRow >= state->tab.directory.count) return;
        String name = state->tab.directory.entries[state->tab.focusedRow].file.name;
        b32 folder = state->tab.directory.entries[state->tab.focusedRow].file.kind == P_FileKind_Directory, open = folder && Prog_TreeIsOpen(state, name);
        u64 to = UINT64_MAX;
        if (way == Right && folder && !open) Prog_TreeToggle(state, name);
        else if (way == Left && open) Prog_TreeToggle(state, name);
        else if (way == Right && open && state->tab.focusedRow + 1 < state->tab.directory.count &&
                 StrIsEqual(Prog_EntryParent(state->tab.directory.entries[state->tab.focusedRow + 1].file.name), name)) to = state->tab.focusedRow + 1;
        else if (way == Left) {
            String parent = Prog_EntryParent(name);
            for (u64 i = state->tab.focusedRow; parent.length && i-- > 0;) if (StrIsEqual(state->tab.directory.entries[i].file.name, parent)) { to = i; break; }
        }
        if (to != UINT64_MAX && Prog_ViewPosition(state, to) != UINT64_MAX) {
            Prog_SelectRow(state, to, 0);
            state->panel.revealFocus = true;
        }
        return;
    }
    if (!state->panel.loading && state->tab.viewCount) {
        // Moves through the rows the filter shows.
        u64 row = state->tab.hasFocus ? Prog_ViewPosition(state, state->tab.focusedRow) : 0;
        if (row == UINT64_MAX) row = 0;
        // In a grid, up and down move a whole line and left and right one item; a line's worth of a page is a line of items.
        u64 step = Max(state->panel.gridColumns, (u64)1);
        if ((way == Left || way == Right) && step == 1) return;
        u64 page = (state->panel.pageRows > 1 ? state->panel.pageRows - 1 : 1) * step;
        u64 last = state->tab.viewCount - 1;
        switch (way) {
            case Up: row = state->tab.groupCount ? Prog_GroupedLineStep(state, row, step, false) : row >= step ? row - step : row; break;
            // Down from a line with nothing under it goes to the last item, as in Explorer.
            case Down: {
                if (!state->tab.hasFocus) break;
                if (state->tab.groupCount) row = Prog_GroupedLineStep(state, row, step, true);
                else row = row + step <= last ? row + step : row / step < last / step ? last : row;
            } break;
            case Left: if (row) --row; break;
            case Right: if (state->tab.hasFocus && row < last) ++row; break;
            case First: row = 0; break;
            case Last: row = last; break;
            case PageUp: row = row > page ? row - page : 0; break;
            case PageDown: row = Min(row + page, last); break;
            default: InvalidPath;
        }
        row = state->tab.view[row];
        if (how & KeyMod_Control) { state->tab.focusedRow = row; state->tab.hasFocus = true; }
        else Prog_SelectRow(state, row, how);
        state->panel.revealFocus = true;
    }
}

function void Prog_OnScrollCenterCamera(Prog_State *state, const Prog_Command *command) { state->panel.revealFocus = state->panel.centerFocus = true; }

function void Prog_OnSelectTyped(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading || !state->tab.viewCount || !state->browser.typed.length) return;
    // A first character looks from the item after the focused one, so typing it again goes on to the next item it begins.
    String typed = Prog_EditText(&state->browser.typed);
    b32 first = Prog_EditStep(&state->browser.typed, 0, 1) == state->browser.typed.length;
    u64 from = state->tab.hasFocus ? Prog_ViewPosition(state, state->tab.focusedRow) : UINT64_MAX;
    from = from == UINT64_MAX ? 0 : from + (first ? 1 : 0);
    for (u64 i = 0; i < state->tab.viewCount; ++i) {
        u64 row = state->tab.view[(from + i) % state->tab.viewCount];
        String name = state->tab.directory.entries[row].file.name;
        if (name.length < typed.length || !Prog_EqualFolded(StrFromTo(name, 0, (i64)typed.length), typed)) continue;
        Prog_SelectRow(state, row, 0);
        state->panel.revealFocus = true;
        break;
    }
}

// There is an item to work on, selected or focused.
function b32 Prog_HasItems(const Prog_State *state, Prog_CommandKind kind)
{
    return !state->panel.loading && (state->tab.selectedCount || (state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count));
}

function b32 Prog_HasFocusedItem(const Prog_State *state, Prog_CommandKind kind)
{
    return !state->panel.loading && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count;
}
