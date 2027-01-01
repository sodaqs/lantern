// The selected items, and a letter typed to get to one.

function void Prog_SelectRow(Prog_State *state, u64 row, KeyMods mods)
{
    u64 at = Prog_ViewPosition(state, row), anchorAt = state->hasAnchor ? Prog_ViewPosition(state, state->anchorRow) : UINT64_MAX;
    if (at == UINT64_MAX) return;
    if (!(mods & KeyMod_Control)) {
        for (u64 i = 0; i < state->directory.count; ++i) state->directory.entries[i].selected = false;
        state->selectedCount = 0;
    }
    if ((mods & KeyMod_Shift) && anchorAt != UINT64_MAX) {
        // The range runs over the rows the filter shows.
        for (u64 i = Min(at, anchorAt); i <= Max(at, anchorAt); ++i) {
            Prog_Entry *entry = &state->directory.entries[state->view[i]];
            if (!entry->selected) ++state->selectedCount;
            entry->selected = true;
        }
    } else {
        state->directory.entries[row].selected = (mods & KeyMod_Control) ? !state->directory.entries[row].selected : true;
        if (state->directory.entries[row].selected) ++state->selectedCount;
        else --state->selectedCount;
        state->anchorRow = row;
        state->hasAnchor = true;
    }
    state->focusedRow = row;
    state->hasFocus = true;
}

// Full paths of the selected rows, or of the focused row when nothing is selected.
function u64 Prog__SelectedPaths(Prog_State *state, Arena *arena, String **paths)
{
    u64 count = state->selectedCount ? state->selectedCount : state->hasFocus ? 1 : 0;
    *paths = ArenaPushArray(arena, Max(count, (u64)1), String);
    u64 at = 0;
    for (u64 i = 0; i < state->directory.count && at < count; ++i) {
        const Prog_Entry *entry = &state->directory.entries[i];
        if (state->selectedCount ? entry->selected : i == state->focusedRow) (*paths)[at++] = Prog_JoinPath(arena, state->directory.path, entry->file.name);
    }
    return at;
}

// Select Typed Item: adds `codepoint` to what was typed, which starts over after a pause, and queues the selection of the item it begins.
function void Prog__TypeToSelect(Prog_State *state, rune codepoint, u64 order)
{
    u64 now = PlatformNowMicroseconds();
    if (now - Min(state->typedTime, now) > 1000000) state->typed.length = state->typed.cursor = state->typed.anchor = 0;
    state->typedTime = now;
    Prog__EditInsert(&state->typed, codepoint);
    Prog_QueueCommand(state, Prog_CommandKind_SelectTyped, 0, 0, order);
}
