// The bookmarks and the places, their order and which are hidden.

function b32 Prog_IsBookmarked(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->bookmarks.header.count; ++i) {
        if (StrIsEqual(state->bookmarks.v[i], path)) return true;
    }
    return false;
}

// Adds `path` at the end of the bookmarks, or removes it when it is one.
function void Prog_ToggleBookmark(Prog_State *state, String path)
{
    if (!path.length) return;
    Scratch scratch = GetScratch();
    u64 count = state->bookmarks.header.count;
    String *paths = ArenaPushArray(scratch.arena, count + 1, String);
    u64 kept = 0;
    for (u64 i = 0; i < count; ++i) {
        if (!StrIsEqual(state->bookmarks.v[i], path)) paths[kept++] = state->bookmarks.v[i];
    }
    if (kept == count) paths[kept++] = path;
    Prog__SetList(&state->bookmarkArena, &state->bookmarks, paths, kept);
    ReleaseScratch(scratch);
    Prog__SaveList(state, Prog_BookmarksFile, state->bookmarks);
}

// Puts `paths` into the bookmarks before position `at`; ones already there move.
function void Prog_PinBookmarks(Prog_State *state, const ArrayStr *paths, u64 at)
{
    if (!paths->header.count) return;
    Scratch scratch = GetScratch();
    u64 count = state->bookmarks.header.count;
    String *result = ArenaPushArray(scratch.arena, count + paths->header.count, String);
    u64 kept = 0;
    at = Min(at, count);
    for (u64 i = 0; i <= count; ++i) {
        if (i == at) {
            for (u64 j = 0; j < paths->header.count; ++j) result[kept++] = paths->v[j];
        }
        if (i == count) break;
        b32 moving = false;
        for (u64 j = 0; j < paths->header.count && !moving; ++j) moving = StrIsEqual(state->bookmarks.v[i], paths->v[j]);
        if (!moving) result[kept++] = state->bookmarks.v[i];
    }
    Prog__SetList(&state->bookmarkArena, &state->bookmarks, result, kept);
    ReleaseScratch(scratch);
    Prog__SaveList(state, Prog_BookmarksFile, state->bookmarks);
}

// Whether the place at `path` is hidden from the sidebar.
function b32 Prog_PlaceHidden(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->placesHidden.header.count; ++i) if (StrIsEqual(state->placesHidden.v[i], path)) return true;
    return false;
}

// Puts the places in the order they were moved to; those it does not name, as a folder new to them, follow in the order they came.
// Orders `drives` as they were first listed in, those new to it last in the system's order, so that one connected later comes last.
// `drives` in the order of `seen`, by their paths, with the ones not in it after, as they came.
function void Prog__SortDrives(Arena *arena, ArrayStr seen, P_ArrayPlace *drives)
{
    u64 count = drives->header.count;
    u64 *ranks = ArenaPushArray(arena, Max(count, (u64)1), u64);
    for (u64 i = 0; i < count; ++i) {
        u64 rank = 0;
        while (rank < seen.header.count && !StrIsEqual(seen.v[rank], drives->v[i].path)) ++rank;
        ranks[i] = rank;
    }
    // ponytail: insertion sort, for the handful of drives there are.
    for (u64 i = 1; i < count; ++i) {
        for (u64 j = i; j > 0 && ranks[j - 1] > ranks[j]; --j) {
            P_Place place = drives->v[j];
            drives->v[j] = drives->v[j - 1], drives->v[j - 1] = place;
            u64 rank = ranks[j];
            ranks[j] = ranks[j - 1], ranks[j - 1] = rank;
        }
    }
}

function void Prog__OrderDrives(Prog_State *state, P_ArrayPlace *drives)
{
    for (u64 i = 0; i < drives->header.count; ++i) {
        b32 seen = false;
        for (u64 k = 0; k < state->drivesSeen.header.count && !seen; ++k) seen = StrIsEqual(state->drivesSeen.v[k], drives->v[i].path);
        if (!seen) ArrayPush(&state->drivesSeenArena, state->drivesSeen, StrCopy(&state->drivesSeenArena, drives->v[i].path));
    }
    Prog__SortDrives(&state->frameArena, state->drivesSeen, drives);
}

function void Prog__OrderPlaces(Prog_State *state)
{
    u64 count = state->places.header.count, at = 0;
    if (!state->placesOrder.header.count || !count) return;
    Scratch scratch = GetScratch();
    P_Place *ordered = ArenaPushArray(scratch.arena, count, P_Place);
    b8 *taken = ArenaPushArray(scratch.arena, count, b8);
    for (u64 o = 0; o < state->placesOrder.header.count; ++o) {
        for (u64 i = 0; i < count; ++i) {
            if (taken[i] || !StrIsEqual(state->places.v[i].path, state->placesOrder.v[o])) continue;
            ordered[at++] = state->places.v[i];
            taken[i] = true;
            break;
        }
    }
    for (u64 i = 0; i < count; ++i) if (!taken[i]) ordered[at++] = state->places.v[i];
    MemCopy(state->places.v, ordered, count * sizeof(P_Place));
    ReleaseScratch(scratch);
}

// Hides the place `index` from the sidebar, or shows it again.
function void Prog_TogglePlaceHidden(Prog_State *state, u64 index)
{
    if (index >= state->places.header.count) return;
    Scratch scratch = GetScratch();
    String path = state->places.v[index].path;
    b32 hidden = Prog_PlaceHidden(state, path);
    String *kept = ArenaPushArray(scratch.arena, state->placesHidden.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->placesHidden.header.count; ++i) if (!StrIsEqual(state->placesHidden.v[i], path)) kept[count++] = state->placesHidden.v[i];
    if (!hidden) kept[count++] = path;
    Prog__SetList(&state->placesHiddenArena, &state->placesHidden, kept, count);
    Prog__SaveList(state, Prog_PlacesHiddenFile, state->placesHidden);
    ReleaseScratch(scratch);
}

// Moves the place `from` to go before the place `before`, one past the last for the end, and keeps the whole order, so that the others stay
// where they are when folders come and go.
function void Prog_MovePlace(Prog_State *state, u64 from, u64 before)
{
    u64 count = state->places.header.count;
    if (from >= count || before > count || before == from || before == from + 1) return;
    P_Place *places = state->places.v, moving = places[from];
    if (before > from) {
        MemMove(&places[from], &places[from + 1], (before - from - 1) * sizeof(P_Place));
        places[before - 1] = moving;
    } else {
        MemMove(&places[before + 1], &places[before], (from - before) * sizeof(P_Place));
        places[before] = moving;
    }
    Scratch scratch = GetScratch();
    String *paths = ArenaPushArray(scratch.arena, count, String);
    for (u64 i = 0; i < count; ++i) paths[i] = places[i].path;
    Prog__SetList(&state->placesOrderArena, &state->placesOrder, paths, count);
    Prog__SaveList(state, Prog_PlacesOrderFile, state->placesOrder);
    ReleaseScratch(scratch);
}

// Every place shown again in the order they come in, which the next listing of them brings.
function void Prog_RestorePlaces(Prog_State *state)
{
    Prog__SetList(&state->placesHiddenArena, &state->placesHidden, NULL, 0);
    Prog__SetList(&state->placesOrderArena, &state->placesOrder, NULL, 0);
    Prog__SaveList(state, Prog_PlacesHiddenFile, state->placesHidden);
    Prog__SaveList(state, Prog_PlacesOrderFile, state->placesOrder);
    state->placesShowHidden = false;
    state->drivesChanged = true;
}

// Explorer's pinned folder that is the bookmarks' row `index`, after their own, those bookmarked or among the places already left out; NULL
// for the bookmarks' own rows and past the end. The bookmarks show these only while places.pinned is on.
function const P_Place *Prog__PinnedBookmark(const Prog_State *state, u64 index)
{
    if (!state->pinnedPlaces || index < state->bookmarks.header.count) return NULL;
    u64 wanted = index - state->bookmarks.header.count;
    for (u64 i = 0; i < state->pinned.header.count; ++i) {
        String path = state->pinned.v[i].path;
        // Not those the bookmarks or the places have already.
        b32 known = false;
        for (u64 k = 0; k < state->bookmarks.header.count && !known; ++k) known = Prog__EqualFolded(state->bookmarks.v[k], path);
        // A place hidden from the sidebar does not show it.
        for (u64 k = 0; k < state->places.header.count && !known; ++k) {
            known = Prog__EqualFolded(state->places.v[k].path, path) && (state->placesShowHidden || !Prog_PlaceHidden(state, state->places.v[k].path));
        }
        if (known) continue;
        if (!wanted--) return &state->pinned.v[i];
    }
    return NULL;
}

// Whether the sidebar row `index` of `group` is one of Explorer's pinned folders, which the bookmarks show but do not keep: not moved, removed
// or renamed there.
function b32 Prog__PinnedRow(const Prog_State *state, Prog_Group group, u64 index)
{
    return group == Prog_Group_Bookmarks && index >= state->bookmarks.header.count;
}

// The folder of sidebar item `index` in `group`; empty when there is no such item.
function String Prog__SidebarPath(const Prog_State *state, Prog_Group group, u64 index)
{
    if (group == Prog_Group_Tree) return (index & UINT32_MAX) < state->treeNodes.header.count ? state->treeNodes.v[index & UINT32_MAX].path : (String){0};
    switch (group) {
        case Prog_Group_Recents: return index < state->recents.header.count ? state->recents.v[index] : (String){0};
        case Prog_Group_Bookmarks: {
            if (index < state->bookmarks.header.count) return state->bookmarks.v[index];
            const P_Place *pinned = Prog__PinnedBookmark(state, index);
            return pinned ? pinned->path : (String){0};
        }
        case Prog_Group_Storage: {
            // The drives, then the shares on the network, then the servers connected to by their addresses.
            if (index < state->drives.header.count) return state->drives.v[index].path;
            index -= state->drives.header.count;
            if (index < state->shares.header.count) return state->shares.v[index].path;
            const Prog_Server *server = Prog_SavedServer((Prog_State *)state, index - state->shares.header.count);
            return server ? Prog_ServerPath((Prog_State *)state, server) : (String){0};
        }
        case Prog_Group_Places: return index < state->places.header.count ? state->places.v[index].path : (String){0};
        default: {
            u32 own = (u32)group - Prog_Group_Count;
            return own < state->userGroupCount && index < state->userGroups[own].folders.header.count ? state->userGroups[own].folders.v[index] : (String){0};
        }
    }
}

// Whether the sidebar folder `path` of `group` is renamed by a slow click and its menu: a bookmark, a recent or one in a group of the user's,
// which the user put there, rather than a place, a drive or This PC; not a drive's root, a folder inside an archive or one of the system's.
function b32 Prog__SidebarRenamable(Prog_Group group, String path)
{
    b32 own = group == Prog_Group_Bookmarks || group == Prog_Group_Recents || ((u32)group >= Prog_Group_Count && group != Prog_Group_Tree);
    String parent = Prog_ParentPath(path), archive = {0}, inner = {0};
    return own && path.length && parent.length && !StrIsEqual(parent, path) && !StrIsEqual(path, Prog_ThisPC) && !P_IsTrashFolder(path) &&
           !P_IsVirtualFolder(path) && !Prog_InArchive(path, &archive, &inner);
}

// Edits a name in its sidebar row, `text` selected to be typed over, as a list rename does: with `naming` 1 the name of the group of the
// user's `group`, with 2 that of the folder `path`, row `index` of sidebar group `group`.
function void Prog__BeginSidebarName(Prog_State *state, u8 naming, u32 group, u64 index, String text, String path)
{
    Prog_CloseMenu(state);
    state->paletteOpen = false;
    if (state->renaming) Prog__EndRename(state, true);
    state->layoutSaving = true;
    state->nameFor = naming;
    state->nameGroup = group;
    state->nameIndex = index;
    ArenaClear(&state->nameArena);
    state->namePath = StrCopy(&state->nameArena, path);
    state->nameSince = state->ui.lastPressTime;
    state->layoutName = (Prog_TextEdit){0};
    u32 length = (u32)Min(text.length, (u64)sizeof(state->layoutName.text) - 1);
    MemCopy(state->layoutName.text, text.value, length);
    state->layoutName.length = state->layoutName.cursor = length;
}

// A new group's name: "New group", numbered past one a group of the user's has.
function String Prog__NewGroupName(Prog_State *state)
{
    String base = Tr("New group"), name = base;
    for (u32 n = 2; n < 1000; ++n) {
        b32 taken = false;
        for (u32 g = 0; g < state->userGroupCount && !taken; ++g) taken = Prog__EqualFolded(state->userGroups[g].name, name);
        if (!taken) break;
        name = StrFormat(&state->frameArena, "%S (%u)", base, n);
    }
    return name;
}
