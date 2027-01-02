// What a folder's listing brings into its panel: its rows, with what was selected and focused among those before, and what follows from them.

// Lets go of an expanded listing's last rows, if they were never taken.
function void Prog__DropPartial(Prog_ListInput *input)
{
    if (!input->partial) return;
    if (input->partial->ready) ArenaRelease(&input->partial->arena);
    P_MutexRelease(&input->partial->mutex);
    input->partial = NULL;
}

// Hands the focus, the selection and the folders' totals of the shown rows on to those of a new listing, and picks what was asked for among them, as
// an item just made or pasted. The row to be renamed then, UINT64_MAX without one.
function u64 Prog__CarryRows(Prog_State *state, Prog_Directory *result, b32 samePath)
{
    String focus = state->tab.hasFocus ? state->tab.directory.entries[state->tab.focusedRow].file.name : (String){0};
    u64 oldFocusedRow = state->tab.focusedRow;
    String anchor = state->tab.hasAnchor ? state->tab.directory.entries[state->tab.anchorRow].file.name : (String){0};
    struct { MapHeader header; struct { String key; b32 value; } *v; } selected = {0};
    if (samePath) {
        for (u64 i = 0; i < state->tab.directory.count; ++i) {
            if (state->tab.directory.entries[i].selected) MapsPut(&state->frameArena, selected, state->tab.directory.entries[i].file.name, true);
        }
    }
    // After a shell command, the one item it created is selected, and renamed after one of New's, as in Explorer.
    // Commands such as Send to a zip may finish after this listing, so the wait spans a few.
    b32 renameCreated = samePath && PlatformNowMicroseconds() < state->panel.renameCreatedUntil;
    if (!renameCreated) state->panel.renameCreatedUntil = 0;
    struct { MapHeader header; struct { String key; b32 value; } *v; } known = {0};
    if (renameCreated) {
        for (u64 i = 0; i < state->tab.directory.count; ++i) MapsPut(&state->frameArena, known, state->tab.directory.entries[i].file.name, true);
    }
    // Refreshes keep the totals of folders that were not modified, so a busy folder is not walked again and again; an expanded
    // listing counted them itself.
    struct { MapHeader header; struct { String key; Prog_Entry *value; } *v; } totals = {0};
    if (samePath && !result->expanded) {
        for (u64 i = 0; i < state->tab.directory.count; ++i) {
            Prog_Entry *old = &state->tab.directory.entries[i];
            if (old->measured) MapsPut(&state->frameArena, totals, old->file.name, old);
        }
    }
    // A name to select applies in another folder too, as Go To's Ctrl+Enter shows an item in its own, though only in its panel.
    b32 picking = state->browser.selectPanel == Prog_PanelId(state);
    String pick = picking ? StrMake((const char *)state->browser.selectText, state->browser.selectLength) : (String){0};
    u64 created = 0, pickRow = UINT64_MAX;
    b32 renameStillThere = false;
    String renameFrom = StrMake((const char *)state->files.renameFrom, state->files.renameFromLength);
    state->tab.hasFocus = state->tab.hasAnchor = false;
    state->tab.selectedCount = 0;
    for (u64 i = 0; i < result->count; ++i) {
        Prog_Entry *entry = &result->entries[i];
        // Each lookup hashes the name, which a big tree has millions of, so empty maps are not asked.
        entry->selected = selected.header.count && MapsGet(selected, b32, entry->file.name);
        state->tab.selectedCount += entry->selected != 0;
        if (samePath && StrIsEqual(focus, entry->file.name)) { state->tab.hasFocus = true; state->tab.focusedRow = i; }
        if (samePath && StrIsEqual(anchor, entry->file.name)) { state->tab.hasAnchor = true; state->tab.anchorRow = i; }
        if (renameCreated && !(known.header.count && MapsGet(known, b32, entry->file.name)) && ++created == 1) pickRow = i;
        if (pick.length && StrIsEqual(pick, entry->file.name)) pickRow = i;
        renameStillThere |= samePath && StrIsEqual(renameFrom, entry->file.name);
        Prog_Entry **old = totals.header.count ? MapsGetPtrNull(totals, entry->file.name) : NULL;
        if (old && (*old)->file.kind == entry->file.kind && (*old)->file.modifiedTimeUnix == entry->file.modifiedTimeUnix) {
            entry->measured = true;
            entry->folders = (*old)->folders;
            entry->files = (*old)->files;
            entry->bytes = (*old)->bytes;
        } else if (!samePath && entry->file.kind == P_FileKind_Directory && !entry->measured && state->browser.sizes.header.count) {
            P_DirectoryTotals *known = MapsGetPtrNull(state->browser.sizes, Prog_JoinPath(&state->frameArena, result->path, entry->file.name));
            if (known) {
                entry->measured = entry->remeasure = true;
                entry->folders = known->folders;
                entry->files = known->files;
                entry->bytes = known->bytes;
            }
        }
    }
    // The focused item gone, deleted or moved away, the one that took its place has the focus, so that the view stays where it is
    // rather than going back to the top for the first row.
    if (samePath && focus.length && !state->tab.hasFocus && result->count) {
        state->tab.hasFocus = true;
        state->tab.focusedRow = Min(oldFocusedRow, result->count - 1);
        if (!state->tab.hasAnchor) state->tab.hasAnchor = true, state->tab.anchorRow = state->tab.focusedRow;
    }
    if (renameCreated && created != 1 && !pick.length) pickRow = UINT64_MAX;
    // The filter resets in another folder unless pinned, though not on a tab's first listing, and gives way to an item that was just created or renamed.
    if ((!samePath && state->tab.directory.path.length && !state->tab.filterSticky) || (pickRow < result->count && Prog_EntryScore(result->entries[pickRow].file.name, Prog_ShownFilter(state, &state->frameArena), NULL) <= 0)) {
        Prog_ClearFilter(state);
    }
    // So do the types shown, which the Types popup set for this folder's.
    if (!samePath && state->tab.directory.path.length && !state->tab.filterSticky) state->tab.types.length = 0;
    b32 renamePicked = (renameCreated && created == 1 && !pick.length && state->panel.createdRenames) || (state->browser.selectRename && pick.length && pickRow < result->count);
    if (picking) state->browser.selectRename = false, state->browser.selectLength = 0;
    if (created) state->panel.renameCreatedUntil = 0;
    // The rename is in the active panel, so another's listing, as the inspector's of the folder being renamed, leaves it.
    if (!renameStillThere && state->currentPanel == state->activePanel) state->files.renaming = false;
    if (pickRow < result->count) {
        for (u64 i = 0; i < result->count; ++i) result->entries[i].selected = i == pickRow;
        state->tab.selectedCount = 1;
        state->tab.hasFocus = state->tab.hasAnchor = true;
        state->tab.focusedRow = state->tab.anchorRow = pickRow;
        state->panel.revealFocus = !state->panel.pickScrollSet;
    }
    // A moved tab's selection, or what was pasted or put back, all of it, by name. A listing of the same folder that holds none
    // of them, as one asked for before they came may, leaves them to the next.
    if (state->panel.pickNames.header.count) {
        struct { MapHeader header; struct { String key; b32 value; } *v; } picked = {0};
        for (u64 i = 0; i < state->panel.pickNames.header.count; ++i) MapsPut(&state->frameArena, picked, state->panel.pickNames.v[i], true);
        u64 held = 0;
        for (u64 i = 0; i < result->count; ++i) held += MapsGet(picked, b32, result->entries[i].file.name) != 0;
        if (held || !samePath) {
            state->tab.selectedCount = 0;
            u64 first = UINT64_MAX;
            for (u64 i = 0; i < result->count; ++i) {
                result->entries[i].selected = MapsGet(picked, b32, result->entries[i].file.name);
                state->tab.selectedCount += result->entries[i].selected != 0;
                if (result->entries[i].selected && first == UINT64_MAX) first = i;
            }
            // The keyboard goes with them, unless a single pick took it.
            if (first != UINT64_MAX && pickRow >= result->count) {
                state->tab.hasFocus = state->tab.hasAnchor = true;
                state->tab.focusedRow = state->tab.anchorRow = first;
                state->panel.revealFocus = true;
            }
            ArenaClear(&state->panel.pickArena);
            state->panel.pickNames = (ArrayStr){0};
        }
    }
    return renamePicked ? pickRow : UINT64_MAX;
}

// The folder's place in the history, a new step or the one gone back or forward to.
function void Prog__NoteHistory(Prog_State *state, const Prog_ListInput *input, const Prog_Directory *result)
{
    if (input->addHistory && (!state->tab.history.header.count || !StrIsEqual(state->tab.history.v[state->tab.historyAt], result->path))) {
        if (state->tab.history.header.count) state->tab.history.header.count = state->tab.historyAt + 1;
        ArrayPush(&state->tab.historyArena, state->tab.history, StrCopy(&state->tab.historyArena, result->path));
        state->tab.historyAt = state->tab.history.header.count - 1;
    } else if (!input->addHistory && state->tab.history.header.count) {
        state->tab.historyAt = input->historyAt;
        // A folder gone, listed as the one above it, is that one in the history too.
        if (state->tab.historyAt < state->tab.history.header.count && !StrIsEqual(result->path, input->path)) {
            state->tab.history.v[state->tab.historyAt] = StrCopy(&state->tab.historyArena, result->path);
        }
    }
}

// What a tree unfolded with all inside it stays unfolded, the request taken once a listing has done it.
function void Prog__KeepUnfolded(Prog_State *state, const Prog_Directory *result)
{
    Prog_SetList(&state->tab.treeAllArena, &state->tab.treeAll, NULL, 0);
    if (result->treeAdded.header.count) {
        Scratch scratch = GetScratch();
        String *open = ArenaPushArray(scratch.arena, state->tab.treeOpen.header.count + result->treeAdded.header.count, String);
        struct { MapHeader header; struct { String key; b32 value; } *v; } known = {0};
        u64 openCount = 0;
        for (u64 i = 0; i < state->tab.treeOpen.header.count; ++i) {
            open[openCount++] = StrCopy(scratch.arena, state->tab.treeOpen.v[i]);
            MapsPut(scratch.arena, known, open[openCount - 1], true);
        }
        for (u64 i = 0; i < result->treeAdded.header.count; ++i) if (!MapsGet(known, b32, result->treeAdded.v[i])) open[openCount++] = result->treeAdded.v[i];
        Prog_SetList(&state->tab.treeArena, &state->tab.treeOpen, open, openCount);
        ReleaseScratch(scratch);
    }
}

// The listing a tree's folder unfolded for eases from the rows there were; one that folded up is done with any listing.
// One that comes while a folder's rows are still easing shut, from a watch, goes on easing in it, the rows after the
// folder rising from where they are into their places.
function void Prog__EaseTree(Prog_State *state)
{
    if (state->browser.treeEaseFolding && state->browser.treeEasePanel == Prog_PanelId(state)) {
        state->browser.treeEaseFolding = state->browser.treeEasePending = false;
        String name = StrMake((const char *)state->browser.treeEaseName, state->browser.treeEaseNameLength);
        u64 at = UINT64_MAX;
        for (u64 v = 0; v < state->tab.viewCount && at == UINT64_MAX; ++v) if (StrIsEqual(state->tab.directory.entries[state->tab.view[v]].file.name, name)) at = v;
        if (at == UINT64_MAX || state->browser.treeEaseRelisted) state->browser.treeEaseStart = 0;
        else state->browser.treeEaseRow = at;
    } else if (state->browser.treeEasePending && state->browser.treeEasePanel == Prog_PanelId(state)) {
        state->browser.treeEasePending = false;
        String name = StrMake((const char *)state->browser.treeEaseName, state->browser.treeEaseNameLength);
        u64 rows = state->tab.viewCount > state->browser.treeEaseBefore ? state->tab.viewCount - state->browser.treeEaseBefore : state->browser.treeEaseBefore - state->tab.viewCount;
        for (u64 v = 0; v < state->tab.viewCount && rows; ++v) {
            if (!StrIsEqual(state->tab.directory.entries[state->tab.view[v]].file.name, name)) continue;
            state->browser.treeEaseRow = v;
            state->browser.treeEaseRows = rows;
            state->browser.treeEaseStart = PlatformNowMicroseconds();
            break;
        }
    }
}

// Shows the listing in place of the rows before it, whose arena it takes the place of.
function void Prog__ShowListing(Prog_State *state, P_Job *job, Prog_Directory *result)
{
    const Prog_ListInput *input = job->input;
    b32 samePath = StrIsEqual(state->tab.directory.path, result->path);
    u64 renamed = Prog__CarryRows(state, result, samePath);
    // Another folder's repository is looked for at once, as after switching to a tab of another folder, since the panel's tabs
    // share one status; the same folder's, listed again, now and then, for commits made meanwhile.
    b32 sameGit = StrIsEqual(state->gitPanel.status.folder, result->path);
    if (!sameGit || PlatformNowMicroseconds() - state->gitPanel.time > Millions(3)) {
        if (!sameGit) state->gitPanel.status = (Prog_GitStatus){ .ahead = -1, .behind = -1 };
        Prog_RequestGitStatus(state, result->path);
    }
    // Its repositories at once for another folder, as after switching to a tab of another folder, since the panel's tabs share
    // them; for the same one listed again, every half minute at most.
    b32 lookForRepos = !StrIsEqual(state->gitPanel.reposPath, result->path) || PlatformNowMicroseconds() - state->gitPanel.reposTime > Millions(30);
    // The folder a panel starts on is not one opened, nor one gone back or forward to, or up to on the way somewhere.
    if (!samePath) {
        state->panel.resetScroll = true;
        Prog_DecayRecents(state, result->path, state->tab.directory.path);
        if (state->tab.directory.path.length && input->addHistory && !input->passing) Prog_AddRecent(state, result->path, false, result->hidden);
    }
    Prog_NoteFolders(state, result->path, result->entries, result->count);
    Prog__NoteHistory(state, input, result);
    // The menu's rows index the listing being replaced; Lantern's own menus have none.
    if (!state->menu.commands) Prog_CloseMenu(state);
    ArenaRelease(&state->tab.directoryArena);
    state->tab.directoryArena = job->arena;
    state->tab.directory = *result;
    Prog__KeepUnfolded(state, result);
    if (result->archive && result->locked) {
        String archive = {0}, inner = {0};
        if (Prog_InArchive(result->path, &archive, &inner)) Prog_AskArchivePassword(state, archive);
    }
    if (lookForRepos) Prog_RequestRepos(state);
    job->arena = (Arena){0};
    ++state->panel.listing;
    Prog_ApplyFilter(state, false);
    Prog_SortByTotals(state);
    // The drive index learns of what changed in a folder shown.
    if (!result->archive) Prog_IndexRefresh(state, result->path);
    Prog_TreeListed(state);
    Prog__EaseTree(state);
    // A walk under way in this folder carries on; refreshes would otherwise restart it forever.
    if (!samePath && state->panel.measureJob) {
        P_RequestCancel(&state->panel.measureJob->cancelToken);
        state->panel.measureJob = NULL;
    }
    Prog_MeasureFolders(state);
    // ponytail: changes between enumerating and starting the watch are missed; start it before the listing if that shows.
    if (!samePath || !state->panel.watch.native) {
        P_DirectoryWatchStart(&state->panel.watch, Prog_WatchedFolder(state), state->wake, state->wakeUser);
        state->panel.watchDirty = false;
    }
    if (state->tab.directory.tree || state->panel.treeWatches.count) Prog_StartTreeWatches(state);
    if (renamed != UINT64_MAX) Prog_BeginRename(state, renamed);
    Prog_WarmPdf(state);
    Prog_WarmMenu(state);
}

// Shows the rows an expanded listing has found so far in place of the shown ones, keeping the focus and the selection by name.
function void Prog_TakePartial(Prog_State *state, Prog_Directory *listed, Arena arena)
{
    if (!StrIsEqual(state->tab.directory.path, listed->path)) {
        ArenaRelease(&arena);
        return;
    }
    String focus = state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count ? state->tab.directory.entries[state->tab.focusedRow].file.name : (String){0};
    String anchor = state->tab.hasAnchor && state->tab.anchorRow < state->tab.directory.count ? state->tab.directory.entries[state->tab.anchorRow].file.name : (String){0};
    struct { MapHeader header; struct { String key; b32 value; } *v; } selected = {0};
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        if (state->tab.directory.entries[i].selected) MapsPut(&state->frameArena, selected, state->tab.directory.entries[i].file.name, true);
    }
    state->tab.hasFocus = state->tab.hasAnchor = false;
    state->tab.selectedCount = 0;
    for (u64 i = 0; i < listed->count; ++i) {
        Prog_Entry *entry = &listed->entries[i];
        entry->selected = selected.header.count && MapsGet(selected, b32, entry->file.name);
        state->tab.selectedCount += entry->selected != 0;
        if (focus.length && StrIsEqual(focus, entry->file.name)) { state->tab.hasFocus = true; state->tab.focusedRow = i; }
        if (anchor.length && StrIsEqual(anchor, entry->file.name)) { state->tab.hasAnchor = true; state->tab.anchorRow = i; }
    }
    // The menu's rows index the listing being replaced; Lantern's own menus have none.
    if (!state->menu.commands) Prog_CloseMenu(state);
    ArenaRelease(&state->tab.directoryArena);
    state->tab.directoryArena = arena;
    state->tab.directory = *listed;
    ++state->panel.listing;
    Prog_ApplyFilter(state, false);
}

function b32 Prog__ListingDone(Prog_State *state, P_Job *job)
{
    Prog_ListInput *input = job->input;
    Prog__DropPartial(input);
    // Another was asked for meanwhile.
    if (input->generation != state->panel.generation) return false;
    state->panel.directoryJob = NULL;
    state->panel.loading = false;
    state->panel.listTook = PlatformNowMicroseconds() - Min(state->panel.listStarted, PlatformNowMicroseconds());
    Prog_Directory *result = job->result;
    if (!result || result->cancelled || P_IsCancelled(&job->cancelToken)) return true;
    // A listing that went through ends the error of one that did not, or any error once the panel shows another folder, but
    // not that of an operation in this folder, which a refresh as the operation changes the folder would otherwise hide.
    if (state->panel.errorListing || result->error.code || !StrIsEqual(state->tab.directory.path, result->path)) {
        ArenaClear(&state->panel.errorArena);
        state->panel.error = (String){0};
        state->panel.errorListing = false;
    }
    // A folder whose server is not connected keeps what it showed, or shows empty in its place, until it is, which is seen to.
    if (result->error.code == P_ServerOffline) {
        b32 kept = StrIsEqual(state->tab.directory.path, result->path) && !Prog_ServerParted(state, result->path);
        result->error = (P_FileError){0};
        result->offline = true;
        Prog_ServerWanted(state, result->path);
        if (kept) {
            state->tab.directory.offline = true;
            state->tab.sort = state->tab.directory.sort;
            state->tab.descending = state->tab.directory.descending;
            state->tab.folderSort = state->tab.directory.folderSort;
            state->tab.showHidden = state->tab.directory.showHidden;
            return true;
        }
    }
    if (result->error.code && result->gone && !input->addHistory) {
        // Nothing above it to show, the tab goes where a new one opens, This PC in place of the folder it showed.
        Prog_RequestDirectory(state, Prog_NewTabPath(state, &state->frameArena, Prog_ThisPC), true, 0);
    } else if (result->error.code) {
        state->panel.errorListing = true;
        // The path as the system writes it.
        state->panel.error = StrFormat(&state->panel.errorArena, "%S: %S", P_NativePath(&state->frameArena, input->path), Prog_Tr(result->error.message));
        state->tab.sort = state->tab.directory.sort;
        state->tab.descending = state->tab.directory.descending;
        state->tab.folderSort = state->tab.directory.folderSort;
        state->tab.showHidden = state->tab.directory.showHidden;
    } else {
        Prog__ShowListing(state, job, result);
    }
    return true;
}

function void Prog__ListingGone(Prog_State *state, P_Job *job)
{
    (void)state;
    Prog__DropPartial(job->input);
}
