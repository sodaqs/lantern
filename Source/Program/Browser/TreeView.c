// Folders unfolded in place in a listing, and the watches on them.

// A tree's rows in its order: each folder's items as they are sorted, right after the folder, and deeper ones after theirs; the items of a
// folder no longer in it are left out. Gives how many stay.
function u64 Prog__TreeOrder(Prog_Entry *entries, u64 count)
{
    if (!count) return 0;
    Scratch scratch = GetScratch();
    // Each item's next one in its folder, in the sorted order, and each folder's first and last, by its path, plus one.
    u64 *next = ArenaPushArrayNoZero(scratch.arena, count, u64);
    struct { MapHeader header; struct { String key; u64 value; } *v; } first = {0}, last = {0};
    for (u64 i = 0; i < count; ++i) {
        next[i] = UINT64_MAX;
        String parent = Prog_EntryParent(entries[i].file.name);
        u64 at = MapsGet(last, u64, parent);
        if (at) next[at - 1] = i;
        else MapsPut(scratch.arena, first, parent, i + 1);
        MapsPut(scratch.arena, last, parent, i + 1);
    }
    // Depth first: an item, then what is in it, then the next one in its folder.
    Prog_Entry *ordered = ArenaPushArrayNoZero(scratch.arena, count, Prog_Entry);
    u64 *stack = ArenaPushArrayNoZero(scratch.arena, count + 1, u64), depth = 0, placed = 0;
    u64 top = MapsGet(first, u64, (String){0});
    if (top) stack[depth++] = top - 1;
    while (depth && placed < count) {
        u64 i = stack[--depth];
        ordered[placed++] = entries[i];
        if (next[i] != UINT64_MAX) stack[depth++] = next[i];
        u64 inside = entries[i].file.kind == P_FileKind_Directory ? MapsGet(first, u64, entries[i].file.name) : 0;
        if (inside) stack[depth++] = inside - 1;
    }
    MemCopy(entries, ordered, placed * sizeof(Prog_Entry));
    ReleaseScratch(scratch);
    return placed;
}

function void Prog__StopTreeWatches(Prog_State *state)
{
    for (u32 i = 0; i < state->panel.treeWatches.count; ++i) P_DirectoryWatchStop(&state->panel.treeWatches.v[i]);
    state->panel.treeWatches.count = 0;
}

// The unfolded folders the tree lists, those whose folders above are unfolded too, copied into `arena` and put in `shown`, as many as treeOpen holds; their count comes back.
function u64 Prog__TreeShownFolders(Arena *arena, const Prog_State *state, String *shown)
{
    Scratch scratch = GetScratchEx(arena);
    struct { MapHeader header; struct { String key; b32 value; } *v; } open = {0};
    for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) MapsPut(scratch.arena, open, state->tab.treeOpen.v[i], true);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) {
        String name = state->tab.treeOpen.v[i];
        b32 shows = true;
        for (u64 c = 0; c < name.length && shows; ++c) shows = name.value[c] != '/' || MapsGet(open, b32, StrFromTo(name, 0, (i64)c));
        if (shows) shown[count++] = StrCopy(arena, name);
    }
    ReleaseScratch(scratch);
    return count;
}

// Watches the folders a tree unfolds as the shown one is, after each listing, as what is unfolded changes with it.
function void Prog_StartTreeWatches(Prog_State *state)
{
    Prog__StopTreeWatches(state);
    if (!state->tab.directory.tree || state->tab.directory.archive) return;
    // Only the folders the tree shows, as those folded inside a folded one wait unwatched.
    Scratch scratch = GetScratch();
    String *shown = ArenaPushArray(scratch.arena, state->tab.treeOpen.header.count + 1, String);
    u64 count = Prog__TreeShownFolders(scratch.arena, state, shown);
    for (u64 i = 0; i < count && state->panel.treeWatches.count < Prog_TreeWatchMax; ++i) {
        String path = Prog_JoinPath(scratch.arena, state->tab.directory.path, shown[i]);
        if (P_DirectoryWatchStart(&state->panel.treeWatches.v[state->panel.treeWatches.count], path, state->wake, state->wakeUser)) ++state->panel.treeWatches.count;
    }
    ReleaseScratch(scratch);
}

// Whether the view shows a tree's nested items, as its rows do; the icon views and columns show only the folder's own.
function b32 Prog_TreeShowsNested(const Prog_State *state)
{
    Prog_View view = state->panel.miller ? Prog_View_List : Prog_ZoomView(state->tab.zoom);
    return view == Prog_View_Details || view == Prog_View_List;
}

// Whether the tree has the folder `name`, a path from the listed one, unfolded.
function b32 Prog_TreeIsOpen(const Prog_State *state, String name)
{
    for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) if (StrIsEqual(state->tab.treeOpen.v[i], name)) return true;
    return false;
}

// Unfolds the tree's folders, or folds them: Open In Tree and Open All In Tree unfold the selected folders, the second with everything inside them as the listing finds it; Close In Tree folds them, keeping what is unfolded inside for when they are unfolded again, and Close All In Tree folds that too.
// A file folds the folder it is in, and opening turns the tree on.
function void Prog_TreeCommand(Prog_State *state, Prog_CommandKind kind)
{
    if (state->panel.loading || !state->tab.directory.count) return;
    b32 opening = kind == Prog_CommandKind_OpenInTree || kind == Prog_CommandKind_OpenAllInTree;
    b32 all = kind == Prog_CommandKind_OpenAllInTree || kind == Prog_CommandKind_CloseAllInTree;
    if (!opening && !state->tab.tree) return;
    Scratch scratch = GetScratch();
    u64 rows = state->tab.selectedCount ? state->tab.selectedCount : 1;
    String *kept = ArenaPushArray(scratch.arena, state->tab.treeOpen.header.count + rows, String), *everything = ArenaPushArray(scratch.arena, rows, String);
    u64 count = 0, everythingCount = 0;
    for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) kept[count++] = StrCopy(scratch.arena, state->tab.treeOpen.v[i]);
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        if (state->tab.selectedCount ? !entry->selected : !(state->tab.hasFocus && i == state->tab.focusedRow)) continue;
        b32 folder = entry->file.kind == P_FileKind_Directory;
        String name = entry->file.name;
        if (opening) {
            if (!folder) continue;
            b32 known = false;
            for (u64 k = 0; k < count && !known; ++k) known = StrIsEqual(kept[k], name);
            if (!known) kept[count++] = name;
            if (all) everything[everythingCount++] = name;
            continue;
        }
        String target = folder && Prog_TreeIsOpen(state, name) ? name : Prog_EntryParent(name);
        if (!target.length) continue;
        u64 left = 0;
        for (u64 k = 0; k < count; ++k) if (!StrIsEqual(kept[k], target) && !(all && Prog_PathInside(kept[k], target))) kept[left++] = kept[k];
        count = left;
    }
    if (opening) state->tab.tree = true;
    Prog_SetList(&state->tab.treeArena, &state->tab.treeOpen, kept, count);
    Prog_SetList(&state->tab.treeAllArena, &state->tab.treeAll, everything, everythingCount);
    ReleaseScratch(scratch);
    Prog_Reload(state);
}

// Unfolds the folder `name` or folds it, with everything unfolded inside it, and lists the folder again to show it.
function void Prog_TreeToggle(Prog_State *state, String name)
{
    Scratch scratch = GetScratch();
    b32 open = Prog_TreeIsOpen(state, name);
    String *kept = ArenaPushArray(scratch.arena, state->tab.treeOpen.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) {
        String folder = state->tab.treeOpen.v[i];
        b32 within = folder.length > name.length && StrIsEqual(StrFromTo(folder, 0, (i64)name.length), name) && folder.value[name.length] == '/';
        if (!(open && (StrIsEqual(folder, name) || within))) kept[count++] = StrCopy(scratch.arena, folder);
    }
    if (!open) kept[count++] = StrCopy(scratch.arena, name);
    Prog_SetList(&state->tab.treeArena, &state->tab.treeOpen, kept, count);
    ReleaseScratch(scratch);
    if (name.length < sizeof(state->browser.treeEaseName)) {
        MemCopy(state->browser.treeEaseName, name.value, name.length);
        state->browser.treeEaseNameLength = (u32)name.length;
        state->browser.treeEasePanel = Prog_PanelId(state);
        state->browser.treeEaseBefore = state->tab.viewCount;
        state->browser.treeEaseOpening = !open;
        state->browser.treeEasePending = !open;
        state->browser.treeEaseFolding = false;
        // Folding up, its rows, those after it inside it, ease shut in the listing there is, which the list lists again once they have.
        u64 at = UINT64_MAX, rows = 0;
        for (u64 v = 0; open && state->ui.animate && v < state->tab.viewCount; ++v) {
            String item = state->tab.directory.entries[state->tab.view[v]].file.name;
            if (at == UINT64_MAX) {
                if (StrIsEqual(item, name)) at = v;
            } else if (item.length > name.length && StrIsEqual(StrFromTo(item, 0, (i64)name.length), name) && item.value[name.length] == '/') {
                ++rows;
            } else {
                break;
            }
        }
        if (at != UINT64_MAX && rows) {
            state->browser.treeEaseRow = at;
            state->browser.treeEaseRows = rows;
            state->browser.treeEaseStart = PlatformNowMicroseconds();
            state->browser.treeEaseFolding = true;
            state->browser.treeEaseRelisted = false;
            return;
        }
    }
    Prog_Reload(state);
}
