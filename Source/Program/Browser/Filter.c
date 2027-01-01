// The filter: which items what was typed keeps and in what order, and the types left out.

// What the filter scores an entry with: its own name, and the folder it is in for a listing of the subfolders too.
function i32 Prog_EntryScore(String name, String filter, u8 *marks)
{
    String leaf = Prog_EntryLeaf(name);
    u64 prefix = name.length - leaf.length;
    return Prog_FuzzyScore(leaf, StrFromTo(name, 0, prefix ? (i64)prefix - 1 : 0), filter, marks ? marks + prefix : NULL, marks);
}

// The filter as the view applies it: as typed, or as typed with the other keyboard layout on when only that finds anything.
function String Prog_ShownFilter(const Prog_State *state, Arena *arena)
{
    String filter = Prog_EditText(&state->filter);
    return state->filterSwapped ? Prog_OtherLayout(arena, filter) : filter;
}

// Filter scores as ranks for a counting sort, best first; scores of Prog_FilterRanks and above tie, which only long texts of several words reach.
enum { Prog_FilterRanks = 8192 };

function u16 Prog_FilterRank(i32 score)
{
    return (u16)(Prog_FilterRanks - 1 - Min(Max(score, 0), (i32)Prog_FilterRanks - 1));
}

enum { Prog_FilterBlock = 4096, Prog_FilterHidden = 0xFFFF };

// The filter's look through a listing: lanes take blocks of its entries in turn and rank each, or leave it out.
typedef struct Prog__FilterLook {
    const Prog_State *state;
    String filter;
    u16 *ranks;
    atomic_int *parentScores;  // per folder of a listing of the subfolders, its part of the score once a lane has worked it out
    atomic_uint_fast64_t next;
} Prog__FilterLook;

enum { Prog_FilterUnscored = INT32_MIN };

// Whether `filter` names `type`; an empty one names every type.
function b32 Prog_TypeShown(const Prog_TypeFilter *filter, String type)
{
    if (!filter->length) return true;
    for (u32 at = 0; at < filter->length;) {
        u32 end = at;
        while (end < filter->length && filter->names[end] != '\n') ++end;
        if (StrIsEqual(StrMake((const char *)filter->names + at, end - at), type)) return true;
        at = end + 1;
    }
    return false;
}

// Adds `type` to `filter`, or takes it out; false when it has no room for it.
function b32 Prog_ToggleType(Prog_TypeFilter *filter, String type)
{
    for (u32 at = 0; at < filter->length;) {
        u32 end = at;
        while (end < filter->length && filter->names[end] != '\n') ++end;
        if (StrIsEqual(StrMake((const char *)filter->names + at, end - at), type)) {
            MemMove(filter->names + at, filter->names + end + 1, filter->length - end - 1);
            filter->length -= end + 1 - at;
            return true;
        }
        at = end + 1;
    }
    if (filter->length + type.length + 1 > sizeof(filter->names)) return false;
    MemCopy(filter->names + filter->length, type.value, type.length);
    filter->length += (u32)type.length;
    filter->names[filter->length++] = '\n';
    return true;
}

function void Prog__FilterLane(void *user, u32 lane)
{
    (void)lane;
    Prog__FilterLook *look = user;
    const Prog_State *state = look->state;
    for (;;) {
        u64 from = atomic_fetch_add(&look->next, 1) * Prog_FilterBlock;
        if (from >= state->directory.count) break;
        u64 to = Min(from + Prog_FilterBlock, state->directory.count);
        for (u64 i = from; i < to; ++i) {
            const Prog_Entry *entry = &state->directory.entries[i];
            b32 hidden = (entry->file.kind == P_FileKind_Directory ? state->hideFolders : state->hideFiles) || !Prog_TypeShown(&state->types, entry->type);
            i32 score = hidden ? 0 : 1;
            if (!hidden && look->filter.length) {
                String name = entry->file.name, leaf = Prog_EntryLeaf(name);
                score = Prog_FuzzyScore(leaf, (String){0}, look->filter, NULL, NULL);
                if (leaf.length < name.length) {
                    // A listing of the subfolders has many entries in each folder, whose part of the score is the same for all of them;
                    // an entry added since the listing has its folder looked at on its own.
                    String folder = StrFromTo(name, 0, (i64)(name.length - leaf.length - 1));
                    b32 listed = entry->parent < state->directory.parentCount && StrIsEqual(state->directory.parents[entry->parent], folder);
                    i32 folderScore = listed ? atomic_load_explicit(&look->parentScores[entry->parent], memory_order_relaxed) : Prog_FilterUnscored;
                    if (folderScore == Prog_FilterUnscored) {
                        folderScore = Prog_FuzzyScore((String){0}, folder, look->filter, NULL, NULL);
                        if (listed) atomic_store_explicit(&look->parentScores[entry->parent], folderScore, memory_order_relaxed);
                    }
                    score += folderScore;
                }
            }
            look->ranks[i] = score > 0 ? Prog_FilterRank(score) : Prog_FilterHidden;
        }
    }
}

function void Prog_ApplyFilter(Prog_State *state, b32 edited)
{
    ProfileScope("ApplyFilter") {
        ArenaClear(&state->viewArena);
        String filter = Prog_EditText(&state->filter);
        state->view = ArenaPushArrayNoZero(&state->viewArena, Max(state->directory.count, (u64)1), u64);
        state->viewCount = state->viewFolders = 0;
        state->selectedCount = 0;
        Scratch scratch = GetScratch();
        // What matches comes best first, folders still before files and in the listing's order within a score;
        // a big listing is ranked on several lanes.
        Prog__FilterLook look = { .state = state, .filter = filter, .ranks = ArenaPushArrayNoZero(scratch.arena, Max(state->directory.count, (u64)1), u16) };
        look.parentScores = ArenaPushArrayNoZero(scratch.arena, Max(state->directory.parentCount, 1u), atomic_int);
        u32 lanes = state->directory.count >= 4 * Prog_FilterBlock ? Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes)) : 1;
        // A filter that finds nothing as it is typed is tried as typed with the other keyboard layout on, as the same keys spell it there.
        String other = Prog_OtherLayout(scratch.arena, filter);
        state->filterSwapped = false;
        for (u32 pass = 0; pass < 2; ++pass) {
            for (u32 i = 0; i < state->directory.parentCount; ++i) atomic_init(&look.parentScores[i], Prog_FilterUnscored);
            atomic_store(&look.next, 0);
            if (lanes > 1) P_RunLanes(lanes, Prog__FilterLane, &look);
            else Prog__FilterLane(&look, 0);
            b32 found = false;
            for (u64 i = 0; i < state->directory.count && !found; ++i) found = look.ranks[i] != Prog_FilterHidden;
            if (found || !other.length || pass) break;
            look.filter = other;
            state->filterSwapped = true;
        }
        u16 *ranks = filter.length ? look.ranks : NULL;
        // A tree's nested items show only in rows.
        state->treeNested = Prog_TreeShowsNested(state);
        b32 flat = state->directory.tree && !state->treeNested;
        for (u64 i = 0; i < state->directory.count; ++i) {
            Prog_Entry *entry = &state->directory.entries[i];
            b32 folder = entry->file.kind == P_FileKind_Directory;
            if (look.ranks[i] != Prog_FilterHidden && !(flat && StrIndexChar(entry->file.name, '/', SSF_None).exists)) {
                if (ranks) ranks[state->viewCount] = look.ranks[i];
                state->view[state->viewCount++] = i;
                state->viewFolders += folder != 0;
            } else {
                entry->selected = false;
            }
            state->selectedCount += entry->selected != 0;
        }
        if (ranks && state->viewCount > 1) {
            u32 *starts = ArenaPushArray(scratch.arena, 2 * Prog_FilterRanks + 1, u32);
            u64 *sorted = ArenaPushArrayNoZero(scratch.arena, state->viewCount, u64);
            for (u64 i = 0; i < state->viewCount; ++i) {
                ranks[i] = (u16)(ranks[i] + (state->directory.entries[state->view[i]].file.kind == P_FileKind_Directory ? 0 : Prog_FilterRanks));
                ++starts[ranks[i] + 1];
            }
            for (u32 r = 0; r < 2 * Prog_FilterRanks; ++r) starts[r + 1] += starts[r];
            for (u64 i = 0; i < state->viewCount; ++i) sorted[starts[ranks[i]]++] = state->view[i];
            MemCopy(state->view, sorted, state->viewCount * sizeof(u64));
        }
        Prog__GroupView(state, scratch.arena);
        ReleaseScratch(scratch);
        // Each row's place in the view, as a filter orders it by how well it matches rather than by row.
        state->viewAt = ArenaPushArrayNoZero(&state->viewArena, Max(state->directory.count, (u64)1), u64);
        for (u64 i = 0; i < state->directory.count; ++i) state->viewAt[i] = UINT64_MAX;
        for (u64 p = 0; p < state->viewCount; ++p) state->viewAt[state->view[p]] = p;
        if (edited || !state->hasFocus || Prog_ViewPosition(state, state->focusedRow) == UINT64_MAX) {
            state->hasFocus = state->viewCount != 0;
            state->focusedRow = state->viewCount ? state->view[0] : 0;
            state->revealFocus = true;
        }
        if (state->hasAnchor && Prog_ViewPosition(state, state->anchorRow) == UINT64_MAX) {
            state->hasAnchor = state->hasFocus;
            state->anchorRow = state->focusedRow;
        }
    }
}

function void Prog_ClearFilter(Prog_State *state)
{
    if (state->filter.length) ++state->filter.version;
    state->filter.length = state->filter.cursor = state->filter.anchor = 0;
    state->filtering = false;
}

// The types of the shown listing for the Types popup, in the order its items first show them, gathered again once it is another listing.
// ponytail: compares each item's type with those found so far, which is quick for the few types a folder has.
function void Prog_GatherTypes(Prog_State *state)
{
    u64 listing = (u64)(uintptr_t)state->directory.entries ^ state->directory.count ^ (state->listing << 40);
    if (state->typesListing == listing && state->typeNames) return;
    state->typesListing = listing;
    ArenaClear(&state->typesArena);
    u64 capacity = Max(Min(state->directory.count, (u64)4096), (u64)1);
    state->typeNames = ArenaPushArray(&state->typesArena, capacity, String);
    state->typeCounts = ArenaPushArray(&state->typesArena, capacity, u64);
    state->typeFirsts = ArenaPushArray(&state->typesArena, capacity, u64);
    state->typeCount = 0;
    u32 last = 0;
    for (u64 i = 0; i < state->directory.count; ++i) {
        String type = state->directory.entries[i].type;
        // Items of a type often come together, so the last one found is tried first.
        u32 at = last < state->typeCount && StrIsEqual(state->typeNames[last], type) ? last : UINT32_MAX;
        for (u32 t = 0; t < state->typeCount && at == UINT32_MAX; ++t) if (StrIsEqual(state->typeNames[t], type)) at = t;
        if (at == UINT32_MAX && state->typeCount < capacity) {
            at = state->typeCount++;
            state->typeNames[at] = StrCopy(&state->typesArena, type);
            state->typeFirsts[at] = i;
        }
        if (at != UINT32_MAX) state->typeCounts[at] += 1, last = at;
    }
}

// The types the Types popup lists for what is typed in its box, by their place among Prog_State.typeNames, into `out`; returns how many.
function u32 Prog_TypeMatches(const Prog_State *state, u32 *out)
{
    String typed = Prog_EditText(&state->typesSearch);
    u32 count = 0;
    for (u32 t = 0; t < state->typeCount; ++t) {
        if (!typed.length || Prog_FuzzyScore(state->typeNames[t], (String){0}, typed, NULL, NULL) > 0) out[count++] = t;
    }
    return count;
}

// What a text box types rather than hands to the hotkeys: a character key, and Space or '/' without modifiers.
function b32 Prog__TypesInBox(Key key, KeyMods mods)
{
    mods &= KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super;
    return Prog_IsCharacterKey(key, mods) || ((key == Key_Space || key == Key_Slash) && !mods);
}
