// The bookmarks and the places, their order and which are hidden.

function b32 Prog_IsBookmarked(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->sidebar.bookmarks.header.count; ++i) {
        if (StrIsEqual(state->sidebar.bookmarks.v[i], path)) return true;
    }
    return false;
}

// Adds `path` at the end of the bookmarks, or removes it when it is one.
function void Prog_ToggleBookmark(Prog_State *state, String path)
{
    if (!path.length) return;
    Scratch scratch = GetScratch();
    u64 count = state->sidebar.bookmarks.header.count;
    String *paths = ArenaPushArray(scratch.arena, count + 1, String);
    u64 kept = 0;
    for (u64 i = 0; i < count; ++i) {
        if (!StrIsEqual(state->sidebar.bookmarks.v[i], path)) paths[kept++] = state->sidebar.bookmarks.v[i];
    }
    if (kept == count) paths[kept++] = path;
    Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, paths, kept);
    ReleaseScratch(scratch);
    Prog_SaveList(state, Prog_BookmarksFile, state->sidebar.bookmarks);
}

// Puts `paths` into the bookmarks before position `at`; ones already there move.
function void Prog_PinBookmarks(Prog_State *state, const ArrayStr *paths, u64 at)
{
    if (!paths->header.count) return;
    Scratch scratch = GetScratch();
    u64 count = state->sidebar.bookmarks.header.count;
    String *result = ArenaPushArray(scratch.arena, count + paths->header.count, String);
    u64 kept = 0;
    at = Min(at, count);
    for (u64 i = 0; i <= count; ++i) {
        if (i == at) {
            for (u64 j = 0; j < paths->header.count; ++j) result[kept++] = paths->v[j];
        }
        if (i == count) break;
        b32 moving = false;
        for (u64 j = 0; j < paths->header.count && !moving; ++j) moving = StrIsEqual(state->sidebar.bookmarks.v[i], paths->v[j]);
        if (!moving) result[kept++] = state->sidebar.bookmarks.v[i];
    }
    Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, result, kept);
    ReleaseScratch(scratch);
    Prog_SaveList(state, Prog_BookmarksFile, state->sidebar.bookmarks);
}

// Whether the place at `path` is hidden from the sidebar.
function b32 Prog_PlaceHidden(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->sidebar.placesHidden.header.count; ++i) if (StrIsEqual(state->sidebar.placesHidden.v[i], path)) return true;
    return false;
}

// `drives` in the order of `seen`, by their paths, with the ones not in it after, as they came.
function void Prog_SortDrives(Arena *arena, ArrayStr seen, P_ArrayPlace *drives)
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

// Orders `drives` as they were first listed in, those new to it last in the system's order, so that one connected later comes last.
function void Prog__OrderDrives(Prog_State *state, P_ArrayPlace *drives)
{
    for (u64 i = 0; i < drives->header.count; ++i) {
        b32 seen = false;
        for (u64 k = 0; k < state->sidebar.drivesSeen.header.count && !seen; ++k) seen = StrIsEqual(state->sidebar.drivesSeen.v[k], drives->v[i].path);
        if (!seen) ArrayPush(&state->sidebar.drivesSeenArena, state->sidebar.drivesSeen, StrCopy(&state->sidebar.drivesSeenArena, drives->v[i].path));
    }
    Prog_SortDrives(&state->frameArena, state->sidebar.drivesSeen, drives);
}

// Puts the places in the order they were moved to; those it does not name, as a folder new to them, follow in the order they came.
function void Prog__OrderPlaces(Prog_State *state)
{
    u64 count = state->sidebar.places.header.count, at = 0;
    if (!state->sidebar.placesOrder.header.count || !count) return;
    Scratch scratch = GetScratch();
    P_Place *ordered = ArenaPushArray(scratch.arena, count, P_Place);
    b8 *taken = ArenaPushArray(scratch.arena, count, b8);
    for (u64 o = 0; o < state->sidebar.placesOrder.header.count; ++o) {
        for (u64 i = 0; i < count; ++i) {
            if (taken[i] || !StrIsEqual(state->sidebar.places.v[i].path, state->sidebar.placesOrder.v[o])) continue;
            ordered[at++] = state->sidebar.places.v[i];
            taken[i] = true;
            break;
        }
    }
    for (u64 i = 0; i < count; ++i) if (!taken[i]) ordered[at++] = state->sidebar.places.v[i];
    MemCopy(state->sidebar.places.v, ordered, count * sizeof(P_Place));
    ReleaseScratch(scratch);
}

// Hides the place `index` from the sidebar, or shows it again.
function void Prog_TogglePlaceHidden(Prog_State *state, u64 index)
{
    if (index >= state->sidebar.places.header.count) return;
    Scratch scratch = GetScratch();
    String path = state->sidebar.places.v[index].path;
    b32 hidden = Prog_PlaceHidden(state, path);
    String *kept = ArenaPushArray(scratch.arena, state->sidebar.placesHidden.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->sidebar.placesHidden.header.count; ++i) if (!StrIsEqual(state->sidebar.placesHidden.v[i], path)) kept[count++] = state->sidebar.placesHidden.v[i];
    if (!hidden) kept[count++] = path;
    Prog_SetList(&state->sidebar.placesHiddenArena, &state->sidebar.placesHidden, kept, count);
    Prog_SaveList(state, Prog_PlacesHiddenFile, state->sidebar.placesHidden);
    ReleaseScratch(scratch);
}

// Moves the place `from` to go before the place `before`, one past the last for the end, and keeps the whole order, so that the others stay
// where they are when folders come and go.
function void Prog_MovePlace(Prog_State *state, u64 from, u64 before)
{
    u64 count = state->sidebar.places.header.count;
    if (from >= count || before > count || before == from || before == from + 1) return;
    P_Place *places = state->sidebar.places.v, moving = places[from];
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
    Prog_SetList(&state->sidebar.placesOrderArena, &state->sidebar.placesOrder, paths, count);
    Prog_SaveList(state, Prog_PlacesOrderFile, state->sidebar.placesOrder);
    ReleaseScratch(scratch);
}

// Every place shown again in the order they come in, which the next listing of them brings.
function void Prog_RestorePlaces(Prog_State *state)
{
    Prog_SetList(&state->sidebar.placesHiddenArena, &state->sidebar.placesHidden, NULL, 0);
    Prog_SetList(&state->sidebar.placesOrderArena, &state->sidebar.placesOrder, NULL, 0);
    Prog_SaveList(state, Prog_PlacesHiddenFile, state->sidebar.placesHidden);
    Prog_SaveList(state, Prog_PlacesOrderFile, state->sidebar.placesOrder);
    state->sidebar.placesShowHidden = false;
    Prog_LookAtDrives(state);
}

// Explorer's pinned folder that is the bookmarks' row `index`, after their own, those bookmarked or among the places already left out; NULL
// for the bookmarks' own rows and past the end. The bookmarks show these only while places.pinned is on.
function const P_Place *Prog__PinnedBookmark(const Prog_State *state, u64 index)
{
    if (!state->options.pinnedPlaces || index < state->sidebar.bookmarks.header.count) return NULL;
    u64 wanted = index - state->sidebar.bookmarks.header.count;
    for (u64 i = 0; i < state->sidebar.pinned.header.count; ++i) {
        String path = state->sidebar.pinned.v[i].path;
        // Not those the bookmarks or the places have already.
        b32 known = false;
        for (u64 k = 0; k < state->sidebar.bookmarks.header.count && !known; ++k) known = Prog_EqualFolded(state->sidebar.bookmarks.v[k], path);
        // A place hidden from the sidebar does not show it.
        for (u64 k = 0; k < state->sidebar.places.header.count && !known; ++k) {
            known = Prog_EqualFolded(state->sidebar.places.v[k].path, path) && (state->sidebar.placesShowHidden || !Prog_PlaceHidden(state, state->sidebar.places.v[k].path));
        }
        if (known) continue;
        if (!wanted--) return &state->sidebar.pinned.v[i];
    }
    return NULL;
}

// Whether the sidebar row `index` of `group` is one of Explorer's pinned folders, which the bookmarks show but do not keep: not moved, removed
// or renamed there.
function b32 Prog_PinnedRow(const Prog_State *state, Prog_Group group, u64 index)
{
    return group == Prog_Group_Bookmarks && index >= state->sidebar.bookmarks.header.count;
}

// The folder of sidebar item `index` in `group`; empty when there is no such item.
function String Prog_SidebarPath(const Prog_State *state, Prog_Group group, u64 index)
{
    if (group == Prog_Group_Tree) return (index & UINT32_MAX) < state->sidebar.treeNodes.header.count ? state->sidebar.treeNodes.v[index & UINT32_MAX].path : (String){0};
    switch (group) {
        case Prog_Group_Recents: return index < state->browser.recents.header.count ? state->browser.recents.v[index] : (String){0};
        case Prog_Group_Bookmarks: {
            if (index < state->sidebar.bookmarks.header.count) return state->sidebar.bookmarks.v[index];
            const P_Place *pinned = Prog__PinnedBookmark(state, index);
            return pinned ? pinned->path : (String){0};
        }
        case Prog_Group_Storage: {
            // The drives, then the shares on the network, then the servers connected to by their addresses.
            if (index < state->sidebar.drives.header.count) return state->sidebar.drives.v[index].path;
            index -= state->sidebar.drives.header.count;
            if (index < state->sidebar.shares.header.count) return state->sidebar.shares.v[index].path;
            const Prog_Server *server = Prog_SavedServer((Prog_State *)state, index - state->sidebar.shares.header.count);
            return server ? Prog_ServerPath((Prog_State *)state, server) : (String){0};
        }
        case Prog_Group_Places: return index < state->sidebar.places.header.count ? state->sidebar.places.v[index].path : (String){0};
        default: {
            u32 own = (u32)group - Prog_Group_Count;
            return own < state->sidebar.userGroupCount && index < state->sidebar.userGroups[own].folders.header.count ? state->sidebar.userGroups[own].folders.v[index] : (String){0};
        }
    }
}

// Whether the sidebar folder `path` of `group` is renamed by a slow click and its menu: a bookmark, a recent or one in a group of the user's,
// which the user put there, rather than a place, a drive or This PC; not a drive's root, a folder inside an archive or one of the system's.
function b32 Prog_SidebarRenamable(Prog_Group group, String path)
{
    b32 own = group == Prog_Group_Bookmarks || group == Prog_Group_Recents || ((u32)group >= Prog_Group_Count && group != Prog_Group_Tree);
    String parent = Prog_ParentPath(path), archive = {0}, inner = {0};
    return own && path.length && parent.length && !StrIsEqual(parent, path) && !StrIsEqual(path, Prog_ThisPC) && !P_IsTrashFolder(path) &&
           !P_IsVirtualFolder(path) && !Prog_InArchive(path, &archive, &inner);
}

// Edits a name in its sidebar row, `text` selected to be typed over, as a list rename does: with `naming` 1 the name of the group of the
// user's `group`, with 2 that of the folder `path`, row `index` of sidebar group `group`.
function void Prog_BeginSidebarName(Prog_State *state, u8 naming, u32 group, u64 index, String text, String path)
{
    Prog_CloseMenu(state);
    Prog_ClosePalette(state);
    if (state->files.renaming) Prog_EndRename(state, true);
    state->sidebar.nameFor = naming;
    state->sidebar.nameGroup = group;
    state->sidebar.nameIndex = index;
    ArenaClear(&state->sidebar.nameArena);
    state->sidebar.namePath = StrCopy(&state->sidebar.nameArena, path);
    state->sidebar.nameSince = state->ui.lastPressTime;
    Prog_TypeName(state, text);
}

// Gives what is being renamed in the sidebar the name `name`, a group or a folder; an empty one leaves it as it was.
function void Prog_EndSidebarName(Prog_State *state, String name)
{
    u8 naming = state->sidebar.nameFor;
    state->sidebar.nameFor = 0;
    if (!name.length) return;
    if (naming == 2) {
        Prog_RenamePath(state, state->sidebar.namePath, name);
        return;
    }
    // A tab would split the group's line in Groups.conf.
    name = StrCopy(&state->frameArena, name);
    for (u64 i = 0; i < name.length; ++i) if (name.value[i] == '\t') ((char *)name.value)[i] = ' ';
    Prog_UserGroupRename(state, state->sidebar.nameGroup, name);
}

// A name being edited whose row is out of sight, folded away or with the sidebar gone, is dropped; while the sidebar is `sliding`, one in it is not.
function void Prog_CheckSidebarName(Prog_State *state, b32 sliding)
{
    b32 naming = state->browser.layoutSaving && state->sidebar.nameFor;
    if (!naming || state->sidebar.nameShown || (sliding && !state->sidebar.hidden && !state->sidebar.uiHidden)) return;
    Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, 0)->panel = 0;
}

// The bookmarks, or the user's folders, Desktop, Documents, Downloads and Pictures, where there is no list of them yet.
function void Prog_LoadBookmarks(Prog_State *state)
{
    b32 found = false;
    Prog_LoadList(state, Prog_BookmarksFile, &state->sidebar.bookmarkArena, &state->sidebar.bookmarks, &found);
    if (found) return;
    Scratch scratch = GetScratch();
    P_ArrayPlace places = P_UserPlaces(scratch.arena);
    String *paths = ArenaPushArray(scratch.arena, places.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < places.header.count; ++i) {
        String name = places.v[i].name;
        if (StrIsEqual(name, S("Desktop")) || StrIsEqual(name, S("Documents")) || StrIsEqual(name, S("Downloads")) || StrIsEqual(name, S("Pictures"))) paths[count++] = places.v[i].path;
    }
    Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, paths, count);
    ReleaseScratch(scratch);
}

// The bookmarks and the folders of the user's groups that are, or are in, the items `from` follow them to `to`.
function void Prog_SidebarMoved(Prog_State *state, const String *from, const String *to, u64 count)
{
    Scratch scratch = GetScratch();
    u64 bookmarks = state->sidebar.bookmarks.header.count;
    String *followed = ArenaPushArray(scratch.arena, Max(bookmarks, (u64)1), String);
    b32 changed = false;
    for (u64 i = 0; i < bookmarks; ++i) {
        followed[i] = Prog_MovedPath(scratch.arena, state->sidebar.bookmarks.v[i], from, to, count);
        changed = changed || followed[i].value != state->sidebar.bookmarks.v[i].value;
    }
    if (changed) {
        Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, followed, bookmarks);
        Prog_SaveList(state, Prog_BookmarksFile, state->sidebar.bookmarks);
    }
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    b32 regrouped = false;
    for (u32 g = 0; g < state->sidebar.userGroupCount; ++g) {
        const ArrayStr *folders = &state->sidebar.userGroups[g].folders;
        groups[g] = state->sidebar.userGroups[g];
        groups[g].folders = (ArrayStr){0};
        for (u64 i = 0; i < folders->header.count; ++i) {
            String folder = Prog_MovedPath(scratch.arena, folders->v[i], from, to, count);
            regrouped = regrouped || folder.value != folders->v[i].value;
            ArrayPush(scratch.arena, groups[g].folders, folder);
        }
    }
    if (regrouped) Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount);
    ReleaseScratch(scratch);
}

// A new group's name: "New group", numbered past one a group of the user's has.
function String Prog_NewGroupName(Prog_State *state)
{
    String base = Tr("New group"), name = base;
    for (u32 n = 2; n < 1000; ++n) {
        b32 taken = false;
        for (u32 g = 0; g < state->sidebar.userGroupCount && !taken; ++g) taken = Prog_EqualFolded(state->sidebar.userGroups[g].name, name);
        if (!taken) break;
        name = StrFormat(&state->frameArena, "%S (%u)", base, n);
    }
    return name;
}
