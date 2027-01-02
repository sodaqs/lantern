// What the commands that focus and select the items of a list do.

function void Prog_OnSelectRow(Prog_State *state, const Prog_Command *command)
{
    if (!state->loading) {
        Prog_SelectRow(state, command->row, command->mods);
        // Ctrl+double-click opens the item in a new tab instead.
        if (command->pressCount == 2 && (command->mods & KeyMod_Control)) Prog_OpenInTabs(state, command->row);
        else if (command->pressCount == 2) Prog_OpenRow(state, command->row);
    }
}

function void Prog_OnToggleCursorSelection(Prog_State *state, const Prog_Command *command)
{
    if (state->loading || !state->hasFocus || state->focusedRow >= state->directory.count) return;
    Prog_Entry *entry = &state->directory.entries[state->focusedRow];
    entry->selected = !entry->selected;
    state->selectedCount = entry->selected ? state->selectedCount + 1 : state->selectedCount - 1;
    state->anchorRow = state->focusedRow;
    state->hasAnchor = true;
}

function void Prog_OnCalcDirsContents(Prog_State *state, const Prog_Command *command)
{
    if (state->loading) return;
    for (u64 i = 0; i < state->directory.count; ++i) {
        Prog_Entry *entry = &state->directory.entries[i];
        b32 wanted = state->selectedCount ? entry->selected : state->hasFocus && i == state->focusedRow;
        if (wanted && entry->file.kind == P_FileKind_Directory && !entry->drive) entry->remeasure = true;
    }
    Prog_MeasureFolders(state);
}

function void Prog_OnMarqueeStart(Prog_State *state, const Prog_Command *command)
{
    state->marqueeAdds = command->mods & (KeyMod_Control | KeyMod_Shift);
    for (u64 i = 0; i < state->directory.count; ++i) state->directory.entries[i].marqueeBase = state->directory.entries[i].selected;
}

function void Prog_OnMarqueeSelect(Prog_State *state, const Prog_Command *command)
{
    if (state->loading) return;
    b32 toggles = (state->marqueeAdds & KeyMod_Control) != 0;
    for (u64 i = 0; i < state->directory.count; ++i) {
        Prog_Entry *entry = &state->directory.entries[i];
        entry->selected = state->marqueeAdds && entry->marqueeBase;
    }
    // Items whose box the selection box touches, found from the grid of the last layout.
    R_Rect box = state->marqueeBox, item = state->gridItem;
    UI_Vec2 pitch = state->gridPitch;
    u64 columns = Max(state->gridColumns, (u64)1), first = UINT64_MAX, last = 0;
    // A grouped list's groups each start their lines under their heading; one without groups is a single group without one.
    Prog_ListGroup whole = { .count = state->viewCount };
    const Prog_ListGroup *groups = state->groupCount ? state->groups : &whole;
    for (u32 g = 0; pitch.x > 0 && pitch.y > 0 && g < Max(state->groupCount, 1u); ++g) {
        const Prog_ListGroup *group = &groups[g];
        f32 below = state->groupCount ? group->top + state->groupHeading : 0;
        u64 lines = (group->count + columns - 1) / columns;
        if (!lines) continue;
        u64 line0 = (u64)MaxF32(0, floorf((box.y0 - below - item.y1) / pitch.y)), line1 = Min(lines - 1, (u64)MaxF32(0, floorf((box.y1 - below - item.y0) / pitch.y)) + 1);
        for (u64 line = line0; line <= line1 && line < lines; ++line) {
            for (u64 column = 0; column < columns; ++column) {
                u64 at = group->start + line * columns + column;
                if (at >= group->start + group->count) break;
                f32 x = (f32)column * pitch.x, y = below + (f32)line * pitch.y;
                if (!(item.x0 + x < box.x1 && box.x0 < item.x1 + x && item.y0 + y < box.y1 && box.y0 < item.y1 + y)) continue;
                Prog_Entry *entry = &state->directory.entries[state->view[at]];
                entry->selected = toggles ? !entry->marqueeBase : true;
                first = Min(first, at);
                last = Max(last, at);
            }
        }
    }
    state->selectedCount = 0;
    for (u64 i = 0; i < state->directory.count; ++i) state->selectedCount += state->directory.entries[i].selected != 0;
    // Focus follows the moving corner; the corner the box began at becomes the anchor for Shift.
    if (first != UINT64_MAX) {
        b32 down = command->pressCount != 0;
        state->focusedRow = state->view[down ? last : first];
        state->anchorRow = state->view[down ? first : last];
        state->hasFocus = state->hasAnchor = true;
    }
}

function void Prog_OnMillerSelect(Prog_State *state, const Prog_Command *command)
{
    Prog_MillerSelect(state, (u32)command->target, command->row, command->pressCount >= 2);
}

function void Prog_OnDeselectAll(Prog_State *state, const Prog_Command *command)
{
    for (u64 i = 0; i < state->directory.count; ++i) state->directory.entries[i].selected = false;
    state->selectedCount = 0;
}

function void Prog_OnSelectAll(Prog_State *state, const Prog_Command *command)
{
    // All of the inspector's text, after a press on it.
    if (command->kind == Prog_CommandKind_SelectAll && state->preview.textFocus && state->preview.shown && !state->preview.hex && state->preview.text.length) {
        state->preview.anchor = 0;
        state->preview.caret = state->preview.text.length;
        return;
    }
    if (!state->loading) {
        b32 select = command->kind == Prog_CommandKind_SelectAll || state->selectedCount < state->viewCount || !state->viewCount;
        for (u64 i = 0; i < state->viewCount; ++i) state->directory.entries[state->view[i]].selected = select;
        state->selectedCount = select ? state->viewCount : 0;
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
    if (state->miller && !how && (way == Left || way == Right) && !state->loading) {
        if (way == Left) {
            String up = Prog_UpPath(state->directory.path);
            if (up.length) Prog_PassToDirectory(state, up);
        } else if (state->hasFocus && state->focusedRow < state->directory.count) {
            const Prog_Entry *entry = &state->directory.entries[state->focusedRow];
            if (entry->file.kind == P_FileKind_Directory || Prog_PreviewsArchive(state, entry)) Prog_OpenRow(state, state->focusedRow);
        }
        return;
    }
    // A tree's rows: Right unfolds the focused folder, or goes into its first item once it is open; Left folds it, or goes up to the
    // folder the item is in.
    if (state->directory.tree && !how && (way == Left || way == Right) && !state->loading && Max(state->gridColumns, (u64)1) == 1) {
        if (!state->hasFocus || state->focusedRow >= state->directory.count) return;
        String name = state->directory.entries[state->focusedRow].file.name;
        b32 folder = state->directory.entries[state->focusedRow].file.kind == P_FileKind_Directory, open = folder && Prog_TreeIsOpen(state, name);
        u64 to = UINT64_MAX;
        if (way == Right && folder && !open) Prog_TreeToggle(state, name);
        else if (way == Left && open) Prog_TreeToggle(state, name);
        else if (way == Right && open && state->focusedRow + 1 < state->directory.count &&
                 StrIsEqual(Prog_EntryParent(state->directory.entries[state->focusedRow + 1].file.name), name)) to = state->focusedRow + 1;
        else if (way == Left) {
            String parent = Prog_EntryParent(name);
            for (u64 i = state->focusedRow; parent.length && i-- > 0;) if (StrIsEqual(state->directory.entries[i].file.name, parent)) { to = i; break; }
        }
        if (to != UINT64_MAX && Prog_ViewPosition(state, to) != UINT64_MAX) {
            Prog_SelectRow(state, to, 0);
            state->revealFocus = true;
        }
        return;
    }
    if (!state->loading && state->viewCount) {
        // Moves through the rows the filter shows.
        u64 row = state->hasFocus ? Prog_ViewPosition(state, state->focusedRow) : 0;
        if (row == UINT64_MAX) row = 0;
        // In a grid, up and down move a whole line and left and right one item; a line's worth of a page is a line of items.
        u64 step = Max(state->gridColumns, (u64)1);
        if ((way == Left || way == Right) && step == 1) return;
        u64 page = (state->pageRows > 1 ? state->pageRows - 1 : 1) * step;
        u64 last = state->viewCount - 1;
        switch (way) {
            case Up: row = state->groupCount ? Prog_GroupedLineStep(state, row, step, false) : row >= step ? row - step : row; break;
            // Down from a line with nothing under it goes to the last item, as in Explorer.
            case Down: {
                if (!state->hasFocus) break;
                if (state->groupCount) row = Prog_GroupedLineStep(state, row, step, true);
                else row = row + step <= last ? row + step : row / step < last / step ? last : row;
            } break;
            case Left: if (row) --row; break;
            case Right: if (state->hasFocus && row < last) ++row; break;
            case First: row = 0; break;
            case Last: row = last; break;
            case PageUp: row = row > page ? row - page : 0; break;
            case PageDown: row = Min(row + page, last); break;
            default: InvalidPath;
        }
        row = state->view[row];
        if (how & KeyMod_Control) { state->focusedRow = row; state->hasFocus = true; }
        else Prog_SelectRow(state, row, how);
        state->revealFocus = true;
    }
}

function void Prog_OnScrollCenterCamera(Prog_State *state, const Prog_Command *command) { state->revealFocus = state->centerFocus = true; }

function void Prog_OnSelectTyped(Prog_State *state, const Prog_Command *command)
{
    if (state->loading || !state->viewCount || !state->typed.length) return;
    // A first character looks from the item after the focused one, so typing it again goes on to the next item it begins.
    String typed = Prog_EditText(&state->typed);
    b32 first = Prog_EditStep(&state->typed, 0, 1) == state->typed.length;
    u64 from = state->hasFocus ? Prog_ViewPosition(state, state->focusedRow) : UINT64_MAX;
    from = from == UINT64_MAX ? 0 : from + (first ? 1 : 0);
    for (u64 i = 0; i < state->viewCount; ++i) {
        u64 row = state->view[(from + i) % state->viewCount];
        String name = state->directory.entries[row].file.name;
        if (name.length < typed.length || !Prog_EqualFolded(StrFromTo(name, 0, (i64)typed.length), typed)) continue;
        Prog_SelectRow(state, row, 0);
        state->revealFocus = true;
        break;
    }
}

// There is an item to work on, selected or focused.
function b32 Prog_HasItems(const Prog_State *state, Prog_CommandKind kind)
{
    return !state->loading && (state->selectedCount || (state->hasFocus && state->focusedRow < state->directory.count));
}

function b32 Prog_HasFocusedItem(const Prog_State *state, Prog_CommandKind kind)
{
    return !state->loading && state->hasFocus && state->focusedRow < state->directory.count;
}
