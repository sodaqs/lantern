// Bookmarks, recents and the rest that follow a folder moved or renamed.

// Adds `path` and the folders listed in it to the folders Go To searches.
#define Prog_MaxKnownFolders 50000
function void Prog_NoteFolders(Prog_State *state, String path, const Prog_Entry *entries, u64 count)
{
    // ponytail: starts over when full; an index that ages out old folders could keep the busy ones.
    if (state->goTo.knownFolders.header.count + count + 1 > Prog_MaxKnownFolders) {
        ArenaClear(&state->goTo.knownArena);
        state->goTo.knownFolders = (ArrayStr){0};
        state->goTo.knownSet = (Prog_PathSet){0};
    }
    for (u64 i = 0; i <= count; ++i) {
        // Of an expanded listing only the folder's own, since the drive index has the rest and a big tree has hundreds of thousands.
        if (i < count && (entries[i].file.kind != P_FileKind_Directory || StrIndexChar(entries[i].file.name, '/', SSF_None).exists)) continue;
        String folder = i < count ? Prog_JoinPath(&state->frameArena, path, entries[i].file.name) : path;
        if (MapsGetPtrNull(state->goTo.knownSet, folder)) continue;
        folder = StrCopy(&state->goTo.knownArena, folder);
        MapsPut(&state->goTo.knownArena, state->goTo.knownSet, folder, true);
        ArrayPush(&state->goTo.knownArena, state->goTo.knownFolders, folder);
    }
}

// Where `path` is after the items `from` moved to `to`: in the place of the one it was or was inside, else where it was.
function String Prog_MovedPath(Arena *arena, String path, const String *from, const String *to, u64 count)
{
    // An item merged into one already there has no place of its own, and what was under it is left as it was.
    for (u64 m = 0; m < count; ++m) if (to[m].length && Prog_IsUnder(path, from[m])) return StrFormat(arena, "%S%S", to[m], StrFrom(path, from[m].length));
    return path;
}

function void Prog_FollowMoved(Prog_State *state, const String *from, const String *to, u64 count)
{
    Scratch scratch = GetScratch();
    for (u32 list = 0; list < 2; ++list) {
        ArrayStr paths = list ? state->browser.recents : state->sidebar.bookmarks;
        String *followed = ArenaPushArray(scratch.arena, Max(paths.header.count, (u64)1), String);
        b32 changed = false;
        for (u64 i = 0; i < paths.header.count; ++i) {
            followed[i] = Prog_MovedPath(scratch.arena, paths.v[i], from, to, count);
            changed = changed || followed[i].value != paths.v[i].value;
        }
        if (!changed) continue;
        if (list) {
            Prog_SetRecents(state, followed, state->browser.recentRanks, paths.header.count);
            if (state->options.storeRecents == Prog_StoreRecents_Persistent) Prog_SaveRecents(state);
        } else {
            Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, followed, paths.header.count);
            Prog_SaveList(state, Prog_BookmarksFile, state->sidebar.bookmarks);
        }
    }
    Prog_OpenedMoved(state, from, to, count);
    // The folders of the groups of the user's too.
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
