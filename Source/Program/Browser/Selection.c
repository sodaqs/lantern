// The selected items, and a letter typed to get to one.

function void Prog_SelectNone(Prog_State *state)
{
    for (u64 i = 0; i < state->tab.directory.count; ++i) state->tab.directory.entries[i].selected = false;
    state->tab.selectedCount = 0;
}

function void Prog_SelectRow(Prog_State *state, u64 row, KeyMods mods)
{
    u64 at = Prog_ViewPosition(state, row), anchorAt = state->tab.hasAnchor ? Prog_ViewPosition(state, state->tab.anchorRow) : UINT64_MAX;
    if (at == UINT64_MAX) return;
    if (!(mods & KeyMod_Control)) Prog_SelectNone(state);
    if ((mods & KeyMod_Shift) && anchorAt != UINT64_MAX) {
        // The range runs over the rows the filter shows.
        for (u64 i = Min(at, anchorAt); i <= Max(at, anchorAt); ++i) {
            Prog_Entry *entry = &state->tab.directory.entries[state->tab.view[i]];
            if (!entry->selected) ++state->tab.selectedCount;
            entry->selected = true;
        }
    } else {
        state->tab.directory.entries[row].selected = (mods & KeyMod_Control) ? !state->tab.directory.entries[row].selected : true;
        if (state->tab.directory.entries[row].selected) ++state->tab.selectedCount;
        else --state->tab.selectedCount;
        state->tab.anchorRow = row;
        state->tab.hasAnchor = true;
    }
    state->tab.focusedRow = row;
    state->tab.hasFocus = true;
}

// Gives the keyboard to the item in `row`, brought into sight.
function void Prog_FocusRow(Prog_State *state, u64 row)
{
    state->tab.focusedRow = row;
    state->tab.hasFocus = true;
    state->panel.revealFocus = true;
}

// Selects the shown folder's items `names` lists, the keyboard on the first, and returns how many there are; those the filter hides are left out, as
// they never are selected.
function u64 Prog_SelectNames(Prog_State *state, const String *names, u64 count)
{
    Scratch scratch = GetScratch();
    struct { MapHeader header; struct { String key; b32 value; } *v; } wanted = {0};
    for (u64 i = 0; i < count; ++i) MapsPut(scratch.arena, wanted, names[i], true);
    u64 first = UINT64_MAX;
    state->tab.selectedCount = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        Prog_Entry *entry = &state->tab.directory.entries[i];
        entry->selected = MapsGet(wanted, b32, entry->file.name) && Prog_ViewPosition(state, i) != UINT64_MAX;
        state->tab.selectedCount += entry->selected != 0;
        if (entry->selected && first == UINT64_MAX) first = i;
    }
    if (first != UINT64_MAX) {
        state->tab.hasAnchor = true;
        state->tab.anchorRow = first;
        Prog_FocusRow(state, first);
    }
    ReleaseScratch(scratch);
    return state->tab.selectedCount;
}

// Full paths of the selected rows, or of the focused row when nothing is selected.
function u64 Prog_SelectedPaths(Prog_State *state, Arena *arena, String **paths)
{
    u64 count = state->tab.selectedCount ? state->tab.selectedCount : state->tab.hasFocus ? 1 : 0;
    *paths = ArenaPushArray(arena, Max(count, (u64)1), String);
    u64 at = 0;
    for (u64 i = 0; i < state->tab.directory.count && at < count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        if (state->tab.selectedCount ? entry->selected : i == state->tab.focusedRow) (*paths)[at++] = Prog_JoinPath(arena, state->tab.directory.path, entry->file.name);
    }
    return at;
}

// Select Typed Item: adds `codepoint` to what was typed, which starts over after a pause, and queues the selection of the item it begins.
function void Prog_TypeToSelect(Prog_State *state, rune codepoint, u64 order)
{
    u64 now = PlatformNowMicroseconds();
    if (now - Min(state->browser.typedTime, now) > 1000000) state->browser.typed.length = state->browser.typed.cursor = state->browser.typed.anchor = 0;
    state->browser.typedTime = now;
    Prog_EditInsert(&state->browser.typed, codepoint);
    Prog_QueueCommand(state, Prog_CommandKind_SelectTyped, 0, 0, order);
}
