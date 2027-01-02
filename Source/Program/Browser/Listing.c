// A folder's listing: asked for, read in a job, and its rows taken as they are found.

function String Prog_EntryModified(Arena *arena, const Prog_Entry *entry)
{
    // A time not known, as of a folder an archive only implies by the paths inside it, shows as the other unknown values do; one still loading is blank.
    if (!entry->file.metadataValid) return (String){0};
    return entry->file.modifiedTimeUnix ? P_FormatFileTime(arena, entry->file.modifiedTimeUnix) : S("--");
}

function b32 Prog_EntryBrokenLink(const Prog_Entry *entry)
{
    return entry->file.linkBroken;
}

// Lists the folder `input` names into `result`, whose rows are kept in `arena`; what the listing is made from, several times their size, goes
// into `drafts`.
function void Prog_ListFolder(Arena *arena, Arena *drafts, Prog_ListInput *input, Prog_Directory *result, const P_CancelToken *cancel)
{
    P_DirectoryResult listing = {0};
    // A folder inside an archive is listed from the archive, or from the copy taken out of one inside another.
    String archive = {0}, inner = {0};
    result->archive = Prog_ResolveArchive(arena, input->path, &archive, &inner, cancel);
    ProfileScope("EnumerateDirectory") listing = result->archive ? P_EnumerateArchive(drafts, archive, inner, cancel)
                                                                 : P_EnumerateDirectory(drafts, input->path, cancel);
    result->error = (P_FileError){ listing.errorCode, StrCopy(arena, listing.errorString) };
    result->cancelled = listing.cancelled;
    result->hidden = listing.hidden;
    result->locked = listing.locked;
    // A folder that is gone, deleted or moved away, lists the nearest folder above it that is still there instead: a tab's, one listed again
    // or one gone back or forward to. One newly gone to shows that it is not there, and the panel stays where it was.
    if (result->error.code && !result->cancelled && !result->archive && !input->expanded && !input->addHistory &&
        result->error.code != P_ServerOffline && !P_PathExists(input->path)) {
        // Not out of the drive it was on, which is gone with it when it was taken away, until the drives are listed again and its tabs go
        // where a new tab would.
        for (String up = Prog_UpPath(input->path); up.length && !StrIsEqual(up, Prog_ThisPC) && !P_IsCancelled(cancel); up = Prog_UpPath(up)) {
            if (input->driveRoot.length && !Prog_IsUnder(up, input->driveRoot)) break;
            if (!P_IsDirectory(up)) continue;
            listing = P_EnumerateDirectory(drafts, up, cancel);
            if (listing.errorCode) break;
            result->path = StrCopy(arena, up);
            result->driveKind = (u8)P_PathDriveKind(up);
            result->error = (P_FileError){0};
            result->cancelled = listing.cancelled;
            result->hidden = listing.hidden;
            break;
        }
        result->gone = result->error.code != 0;
    }
    if (result->error.code || result->cancelled) return;
    P_FileArray files = listing.files;
    Prog__CountFound(input, files.v, files.header.count);
    if (input->tree && input->treeOpenCount) ProfileScope("TreeFolders") {
        // A tree lists its unfolded folders too, their items named by their path from the listed folder; one gone since is left out.
        P_FileArray all = {0};
        for (u64 i = 0; i < files.header.count; ++i) ArrayPush(drafts, all, files.v[i]);
        // A folder unfolded with all inside it has its subfolders listed after it as they are found, which the result names.
        // A folder found that is unfolded already is listed once; the subfolders added stop at a number that keeps the list and its lookups quick.
        ArrayStr folders = {0};
        struct { MapHeader header; struct { String key; b32 value; } *v; } listed = {0};
        for (u64 o = 0; o < input->treeOpenCount; ++o) {
            ArrayPush(drafts, folders, input->treeOpen[o]);
            MapsPut(drafts, listed, input->treeOpen[o], true);
        }
        for (u64 o = 0; o < folders.header.count && !P_IsCancelled(cancel); ++o) {
            String folder = folders.v[o];
            P_DirectoryResult inside = result->archive ? P_EnumerateArchive(drafts, archive, inner.length ? Prog_JoinPath(drafts, inner, folder) : folder, cancel)
                                                       : P_EnumerateDirectory(drafts, Prog_JoinPath(drafts, input->path, folder), cancel);
            if (inside.errorCode || inside.cancelled) continue;
            b32 everything = false;
            for (u64 a = 0; a < input->treeAllCount && !everything; ++a) everything = Prog_PathInside(folder, input->treeAll[a]);
            for (u64 i = 0; i < inside.files.header.count; ++i) {
                P_File file = inside.files.v[i];
                file.name = StrFormat(drafts, "%S/%S", folder, file.name);
                ArrayPush(drafts, all, file);
                if (everything && file.kind == P_FileKind_Directory && !file.symbolicLink && (!file.hidden || input->showHidden) && !MapsGet(listed, b32, file.name) &&
                    result->treeAdded.header.count < 1000) {
                    ArrayPush(drafts, folders, file.name);
                    ArrayPush(arena, result->treeAdded, StrCopy(arena, file.name));
                    MapsPut(drafts, listed, file.name, true);
                }
            }
        }
        files = all;
    }
    if (input->expanded) ProfileScope("ExpandDirectory") {
        // Lanes on threads of their own list folders from one shared stack, keeping what they find apart; links are not followed and
        // unreadable folders are skipped.
        Prog__Walk walk = { .input = input, .cancel = cancel, .top = files, .base = result, .nextPartial = PlatformNowMicroseconds() + UINT64_C(150000) };
        if (!P_MutexInit(&walk.mutex)) {
            result->cancelled = true;
            return;
        }
        if (!P_ConditionInit(&walk.condition)) {
            P_MutexRelease(&walk.mutex);
            result->cancelled = true;
            return;
        }
        for (u64 i = 0; i < files.header.count; ++i) {
            const P_File *folder = &files.v[i];
            if (folder->kind == P_FileKind_Directory && !folder->symbolicLink && (!folder->hidden || input->showHidden)) ArrayPush(&walk.arena, walk.pending, folder->name);
        }
        u32 lanes = Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes));
        P_RunLanes(lanes, Prog__WalkLane, &walk);
        P_ConditionRelease(&walk.condition);
        P_MutexRelease(&walk.mutex);
        u64 total = files.header.count;
        for (u32 i = 0; i < lanes; ++i) total += walk.lanes[i].found.header.count;
        P_FileArray all = {0};
        ArrayReserve(drafts, all, total);
        for (u64 i = 0; i < files.header.count; ++i) ArrayPush(drafts, all, files.v[i]);
        for (u32 i = 0; i < lanes; ++i) {
            for (u64 j = 0; j < walk.lanes[i].found.header.count; ++j) {
                P_File file = walk.lanes[i].found.v[j];
                file.name = StrCopy(drafts, file.name);
                ArrayPush(drafts, all, file);
            }
            ArenaRelease(&walk.lanes[i].arena);
        }
        ArenaRelease(&walk.arena);
        if (P_IsCancelled(cancel)) {
            result->cancelled = true;
            return;
        }
        files = all;
    }
    Prog__FillListing(arena, drafts, input, files, result, cancel);
}

// The rows of `files` in `result`: the shown ones with their type names, an expanded listing's folder totals, sorted.
// They are made in `drafts` and end in `arena` alone, with only their own names, so that a big folder takes no more than its rows.
function void Prog__FillListing(Arena *arena, Arena *drafts, const Prog_ListInput *input, P_FileArray files, Prog_Directory *result, const P_CancelToken *cancel)
{
    Prog_Entry *rows = ArenaPushArray(drafts, Max(files.header.count, (u64)1), Prog_Entry);
    // The walk keeps each folder's items together, so that a folder is a run of them.
    String *parents = input->expanded ? ArenaPushArrayNoZero(drafts, Max(files.header.count, (u64)1), String) : NULL;
    // Type names repeat per type, so each is asked of the system once per listing.
    struct { MapHeader header; struct { String key; String value; } *v; } types = {0};
    // The keys are made in scratch, and only a type seen for the first time keeps a copy.
    Scratch keys = GetScratchEx(arena);
    ProfileScope("ListEntries") for (u64 i = 0; i < files.header.count; ++i) {
        if (P_IsCancelled(cancel)) {
            result->cancelled = true;
            result->count = 0;
            ReleaseScratch(keys);
            return;
        }
        P_File file = files.v[i];
        if (file.kind == P_FileKind_Directory) ++result->totalFolders;
        else ++result->totalFiles;
        if ((file.hidden && !input->showHidden) || (file.system && !input->showSystem)) continue;
        Prog_Entry *entry = &rows[result->count++];
        entry->file = file;
        for (u32 r = 0; r < input->recentCount && !entry->recent; ++r) entry->recent = (b8)StrIsEqual(file.name, input->recentNames[r]);
        entry->recentFirst = (b8)(entry->recent && input->sortRecents);
        result->recentCount += entry->recent ? 1 : 0;
        result->folderCount += file.kind == P_FileKind_Directory;
        if (parents) {
            String parent = Prog_EntryParent(file.name);
            if (!result->parentCount || !StrIsEqual(parents[result->parentCount - 1], parent)) parents[result->parentCount++] = parent;
            entry->parent = result->parentCount - 1;
        }
        u64 mark = ArenaPos(keys.arena);
        String typeKey = P_FileTypeKey(keys.arena, file.name, file.kind);
        String *type = MapsGetPtrNull(types, typeKey);
        if (type) {
            entry->type = *type;
        } else {
            entry->type = P_FileTypeName(arena, file.name, file.kind);
            MapsPut(drafts, types, StrCopy(drafts, typeKey), entry->type);
        }
        ArenaPopTo(keys.arena, mark);
        if (file.symbolicLink) entry->type = Prog_EntryBrokenLink(entry) ? TrMark("Broken link") : file.kind == P_FileKind_Directory ? TrMark("Folder link") : TrMark("Link");
    }
    ReleaseScratch(keys);
    if (input->expanded) ProfileScope("FolderTotals") {
        // The walk saw everything below each folder, so folder totals come from the listing instead of measure jobs.
        // Hidden items count only when they are shown.
        struct { MapHeader header; struct { String key; u64 value; } *v; } folders = {0};
        for (u64 i = 0; i < result->count; ++i) {
            Prog_Entry *entry = &rows[i];
            if (entry->file.kind != P_FileKind_Directory) continue;
            entry->measured = true;
            MapsPut(drafts, folders, entry->file.name, i + 1);
        }
        for (u64 i = 0; i < result->count; ++i) {
            const Prog_Entry *entry = &rows[i];
            for (String parent = Prog_EntryParent(entry->file.name); parent.length; parent = Prog_EntryParent(parent)) {
                u64 at = MapsGet(folders, u64, parent);
                if (!at) break;
                Prog_Entry *owner = &rows[at - 1];
                if (entry->file.kind == P_FileKind_Directory) {
                    ++owner->folders;
                } else {
                    ++owner->files;
                    owner->bytes += entry->file.size;
                }
            }
        }
    }
    result->entries = ArenaPushArrayNoZero(arena, Max(result->count, (u64)1), Prog_Entry);
    Prog_Entry *sorted = NULL;
    ProfileScope("SortEntries") sorted = Prog_SortEntries(rows, result->entries, result->count, input->sort, input->descending, input->folderSort, cancel);
    result->tree = input->tree;
    if (!sorted) {
        result->cancelled = true;
        result->count = result->parentCount = 0;
        return;
    }
    if (input->tree) result->count = Prog__TreeOrder(result->entries, result->count);
    for (u64 i = 0; i < result->count; ++i) result->entries[i].file.name = StrCopy(arena, result->entries[i].file.name);
    if (result->parentCount) {
        result->parents = ArenaPushArrayNoZero(arena, result->parentCount, String);
        for (u32 i = 0; i < result->parentCount; ++i) result->parents[i] = StrCopy(arena, parents[i]);
    }
}

function void Prog__ListingRun(P_Job *job)
{
    Prog_ListInput *input = job->input;
    Prog_Directory *result = ArenaPushStruct(&job->arena, Prog_Directory);
    job->result = result;
    result->path = input->path;
    result->sort = input->sort;
    result->descending = input->descending;
    result->folderSort = input->folderSort;
    result->showHidden = input->showHidden;
    result->expanded = input->expanded;
    result->driveKind = StrIsEqual(input->path, Prog_ThisPC) ? P_DriveKind_SolidState : (u8)P_PathDriveKind(input->path);
    // This PC lists the drives.
    if (StrIsEqual(input->path, Prog_ThisPC)) {
        P_ArrayPlace drives = P_Drives(&job->arena, false);
        // In the order the sidebar has them, of when each first came.
        Prog_SortDrives(&job->arena, input->drivesSeen, &drives);
        result->entries = ArenaPushArray(&job->arena, Max(drives.header.count, (u64)1), Prog_Entry);
        for (u64 i = 0; i < drives.header.count; ++i) {
            const P_Place *drive = &drives.v[i];
            Prog_Entry *entry = &result->entries[result->count++];
            entry->file = (P_File){ .name = drive->path, .kind = P_FileKind_Directory, .size = drive->totalBytes, .metadataValid = drive->totalBytes != 0 };
            entry->drive = true;
            entry->label = drive->name;
            entry->type = drive->type;
            entry->fileSystem = drive->fileSystem;
            entry->freeBytes = drive->freeBytes;
            entry->measured = true;
        }
        result->totalFolders = result->folderCount = result->count;
        // In that order by name, which their names, as "Local Disk (C:)", do not keep; by size, free space and the like, sorted.
        if (input->sort != Prog_Sort_Name) {
            Prog_Entry *buffer = ArenaPushArray(&job->arena, Max(result->count, (u64)1), Prog_Entry);
            Prog_Entry *sorted = Prog_SortEntries(result->entries, buffer, result->count, input->sort, input->descending, Prog_FolderSort_Mixed, &job->cancelToken);
            if (sorted) result->entries = sorted;
        }
        return;
    }
    // The Recycle Bin lists what it holds, each with its own name, where it came from and when it went.
    if (P_IsTrashFolder(input->path)) {
        P_ArrayTrashed binned = P_ListTrash(&job->arena, input->path, &job->cancelToken);
        result->entries = ArenaPushArray(&job->arena, Max(binned.header.count, (u64)1), Prog_Entry);
        for (u64 i = 0; i < binned.header.count; ++i) {
            const P_Trashed *item = &binned.v[i];
            b32 folder = item->file.kind == P_FileKind_Directory;
            if (folder) ++result->totalFolders;
            else ++result->totalFiles;
            if (item->file.hidden && !input->showHidden) continue;
            Prog_Entry *entry = &result->entries[result->count++];
            entry->file = item->file;
            entry->label = item->name;
            entry->original = item->original;
            entry->deletedTimeUnix = item->deletedTimeUnix;
            entry->type = P_FileTypeName(&job->arena, item->name, item->file.kind);
            entry->measured = folder;
            entry->bytes = folder ? item->file.size : 0;
            result->folderCount += folder ? 1 : 0;
        }
        Prog_Entry *buffer = ArenaPushArray(&job->arena, Max(result->count, (u64)1), Prog_Entry);
        Prog_Entry *sorted = Prog_SortEntries(result->entries, buffer, result->count, input->sort, input->descending, input->folderSort, &job->cancelToken);
        if (sorted) result->entries = sorted;
        else result->cancelled = true;
        return;
    }
    Arena drafts = {0};
    Prog_ListFolder(&job->arena, &drafts, input, result, &job->cancelToken);
    ArenaRelease(&drafts);
}

global const Prog_JobType Prog_ListingJob = { .name = "Listing", .queue = Prog_Queue_Quick, .run = Prog__ListingRun, .done = Prog__ListingDone, .gone = Prog__ListingGone };

function void Prog_RequestDirectory(Prog_State *state, String path, b32 addHistory, u64 historyAt)
{
    // A partition not mounted is listed among the drives by its device, and opening it, or its device typed, mounts it, then goes to where it
    // was mounted; folders in /dev, such as /dev/shm, are listed.
    b32 device = false;
    for (u64 i = 0; i < state->sidebar.drives.header.count && !device; ++i) device = StrIsEqual(state->sidebar.drives.v[i].path, path);
    b32 inDev = StrIsEqual(StrFromTo(path, 0, 5), S("/dev/"));
    if (inDev && (device || (P_PathExists(path) && !P_IsDirectory(path)))) {
        Prog_OpenServer(state, path, (String){0}, false);
        return;
    }
    if (Prog_IsServerAddress(path)) {
        // A server is connected to first, and its folder opens once it is; the folders a run starts with show meanwhile, as they come back on
        // their own. An address without a folder opens the one the server starts in, which only connecting tells.
        b32 bare = path.length == Prog_ServerRoot(path).length, first = !state->tab.directory.path.length;
        if (!P_IsServerPath(path) || bare || (addHistory && !first && P_ServerStateOf(path) != P_ServerState_On)) {
            // The path may be the server's own text, which connecting makes anew.
            path = StrCopy(&state->frameArena, path);
            if (first) Prog_RequestDirectory(state, Prog_ThisPC, addHistory, historyAt);
            Prog_OpenServer(state, path, (String){0}, false);
            return;
        }
    }
    Prog__FollowTrail(state, path);
    // Going to a folder that holds the shown one, by Up, Back or the path, selects the folder it came from; This PC
    // selects the drive.
    String from = state->tab.directory.path, child = {0};
    if (StrIsEqual(path, Prog_ThisPC) && StrIsEqual(Prog_UpPath(from), Prog_ThisPC)) child = from;
    else if (!StrIsEqual(from, path) && Prog_IsUnder(from, path)) {
        child = StrFrom(from, path.length + (path.value[path.length - 1] == '/' ? 0 : 1));
        Index slash = StrIndexChar(child, '/', SSF_None);
        if (slash.exists) child = StrFromTo(child, 0, (i64)slash.value);
    }
    if (child.length && !state->browser.selectLength) Prog_SelectNext(state, child);
    // Another folder brings its kept view, or the panel's own back; a reload keeps what is shown.
    if (!StrIsEqual(path, state->tab.directory.path)) Prog__ApplyFolderView(state, path);
    if (state->panel.directoryJob) P_RequestCancel(&state->panel.directoryJob->cancelToken);
    P_Job *job = Prog_JobCreate(state, &Prog_ListingJob, Prog_PanelId(state));
    Prog_ListInput *input = job->input = ArenaPushStruct(&job->arena, Prog_ListInput);
    input->path = StrCopy(&job->arena, path);
    input->generation = ++state->panel.generation;
    input->sort = state->tab.sort;
    input->descending = state->tab.descending;
    input->folderSort = state->tab.folderSort;
    input->showSystem = state->options.showSystem;
    // Another folder starts flat unless the filter is pinned.
    if (state->tab.directory.path.length && !StrIsEqual(path, state->tab.directory.path) && !state->tab.filterSticky) state->tab.expanded = false;
    // A tree starts folded in another folder.
    if (state->tab.directory.path.length && !StrIsEqual(path, state->tab.directory.path)) {
        Prog_SetList(&state->tab.treeArena, &state->tab.treeOpen, NULL, 0);
        Prog_SetList(&state->tab.treeAllArena, &state->tab.treeAll, NULL, 0);
        Prog_SetList(&state->tab.groupArena, &state->tab.groupsFolded, NULL, 0);
        // The groupings only the bin or This PC have end with leaving them.
        if (!Prog_GroupingApplies(path, (Prog_GroupBy)state->tab.groupBy)) state->tab.groupBy = Prog_GroupBy_None;
    }
    input->showHidden = state->tab.showHidden;
    input->expanded = state->tab.expanded;
    input->tree = state->tab.tree && !state->tab.expanded;
    // Only the unfolded folders whose folders above are unfolded too show; the rest wait, kept unfolded, for those to be.
    if (input->tree && state->tab.treeOpen.header.count) {
        input->treeOpen = ArenaPushArray(&job->arena, state->tab.treeOpen.header.count, String);
        input->treeOpenCount = Prog__TreeShownFolders(&job->arena, state, input->treeOpen);
    }
    if (input->tree && state->tab.treeAll.header.count) {
        input->treeAllCount = state->tab.treeAll.header.count;
        input->treeAll = ArenaPushArray(&job->arena, input->treeAllCount, String);
        for (u64 i = 0; i < input->treeAllCount; ++i) input->treeAll[i] = StrCopy(&job->arena, state->tab.treeAll.v[i]);
    }
    if (input->expanded) {
        input->partial = ArenaPushStruct(&job->arena, Prog_Partial);
        if (!P_MutexInit(&input->partial->mutex)) input->partial = NULL;
    }
    input->addHistory = addHistory;
    input->historyAt = historyAt;
    // The innermost drive's: the system's root holds them all.
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) {
        String root = state->sidebar.drives.v[i].path;
        if (root.length > input->driveRoot.length && Prog_IsUnder(path, root) && Prog_UpPath(root).length && !StrIsEqual(Prog_UpPath(root), Prog_ThisPC)) {
            input->driveRoot = StrCopy(&job->arena, root);
        }
    }
    if (StrIsEqual(path, Prog_ThisPC)) {
        for (u64 i = 0; i < state->sidebar.drivesSeen.header.count; ++i) ArrayPush(&job->arena, input->drivesSeen, StrCopy(&job->arena, state->sidebar.drivesSeen.v[i]));
    }
    input->passing = state->browser.requestPassing;
    state->browser.requestPassing = false;
    // The recents inside the folder, by name, for the listing to mark and sort first.
    if (state->options.showRecents || state->options.sortRecents) {
        input->recentNames = ArenaPushArray(&job->arena, Max(state->browser.recents.header.count, (u64)1), String);
        for (u64 i = 0; i < state->browser.recents.header.count; ++i) {
            String recent = state->browser.recents.v[i];
            if (StrIsEqual(Prog_UpPath(recent), path)) input->recentNames[input->recentCount++] = StrCopy(&job->arena, Prog_EntryLeaf(recent));
        }
        input->sortRecents = state->options.sortRecents;
    }
    state->panel.directoryJob = job;
    state->panel.listStarted = PlatformNowMicroseconds();
    // A walk through the whole tree counts the folders itself, so counting them at the same time would only slow it down.
    if (input->expanded && state->panel.measureJob) {
        P_RequestCancel(&state->panel.measureJob->cancelToken);
        state->panel.measureJob = NULL;
    }
    // Refreshing the shown folder keeps its rows usable until the new listing replaces them.
    state->panel.loading = !StrIsEqual(path, state->tab.directory.path);
    ArenaClear(&state->panel.errorArena);
    state->panel.error = (String){0};
    P_JobSubmit(job);
}

// What the list would show of a folder, sorted as a list by name sorts it, folders first; This PC's drives in the system's order. The folder
// dropdown and the Miller columns have types of their own for it.
function void Prog__FilesRun(P_Job *job)
{
    const Prog__FilesInput *input = job->input;
    Prog__FilesListed *result = job->result = ArenaPushStruct(&job->arena, Prog__FilesListed);
    if (StrIsEqual(input->folder, Prog_ThisPC)) {
        P_ArrayPlace drives = P_Drives(&job->arena, false);
        result->items = ArenaPushArray(&job->arena, Max(drives.header.count, (u64)1), Prog_Entry);
        for (u64 i = 0; i < drives.header.count; ++i) {
            result->items[i] = (Prog_Entry){ .file = { .name = drives.v[i].path, .kind = P_FileKind_Directory }, .drive = true, .label = drives.v[i].name };
        }
        result->count = drives.header.count;
        return;
    }
    String archive = {0}, inner = {0};
    P_DirectoryResult listing = Prog_ResolveArchive(&job->arena, input->folder, &archive, &inner, &job->cancelToken) ? P_EnumerateArchive(&job->arena, archive, inner, &job->cancelToken)
                                                                             : P_EnumerateDirectory(&job->arena, input->folder, &job->cancelToken);
    u64 count = listing.files.header.count, kept = 0;
    Prog_Entry *entries = ArenaPushArray(&job->arena, Max(count, (u64)1), Prog_Entry), *sorted = ArenaPushArrayNoZero(&job->arena, Max(count, (u64)1), Prog_Entry);
    for (u64 i = 0; i < count; ++i) {
        const P_File *file = &listing.files.v[i];
        if ((input->showHidden || !file->hidden) && (input->showSystem || !file->system)) entries[kept++].file = *file;
    }
    result->items = Prog_SortEntries(entries, sorted, kept, Prog_Sort_Name, false, Prog_FolderSort_First, &job->cancelToken);
    result->count = result->items ? kept : 0;
}

// Whether a panel walks the tree of an expanded listing.
function b32 Prog_AnyWalking(const Prog_State *state)
{
    b32 result = state->panel.directoryJob && ((const Prog_ListInput *)state->panel.directoryJob->input)->expanded;
    for (u32 i = 0; i < state->panelCount; ++i) {
        const P_Job *job = i != state->currentPanel ? state->panels[i].panel.directoryJob : NULL;
        if (job) result |= ((const Prog_ListInput *)job->input)->expanded;
    }
    return result;
}

// The rows an expanded listing found so far, while its walk goes on.
function b32 Prog__TakeFoundSoFar(Prog_State *state)
{
    Prog_ListInput *walking = state->panel.directoryJob ? state->panel.directoryJob->input : NULL;
    if (!walking || !walking->partial) return false;
    Prog_Partial *partial = walking->partial;
    P_MutexLock(&partial->mutex);
    b32 ready = partial->ready;
    Arena arena = partial->arena;
    Prog_Directory listed = partial->directory;
    partial->ready = false;
    partial->arena = (Arena){0};
    P_MutexUnlock(&partial->mutex);
    if (ready) Prog_TakePartial(state, &listed, arena);
    return ready;
}

// Sees what changed in the current panel's folder, and lists it again.
function b32 Prog__WatchFolder(Prog_State *state, u64 now)
{
    b32 result = false;
    if (P_DirectoryWatchTakeChanged(&state->panel.watch)) state->panel.watchDirty = true;
    for (u32 i = 0; i < state->panel.treeWatches.count; ++i) {
        if (P_DirectoryWatchTakeChanged(&state->panel.treeWatches.v[i])) state->panel.watchDirty = true;
    }
    // A Miller column whose folder changed is listed again while it shows, else once it shows again.
    for (u32 i = 0; state->panel.millerColumns && i < Prog_MillerSlots; ++i) {
        Prog_MillerColumn *column = &state->panel.millerColumns->v[i];
        if (P_DirectoryWatchTakeChanged(&column->watch)) {
            column->stale = true;
            result = true;
        }
    }
    // A change while the folder is being listed reloads it once that is done, which wakes the window. A folder that keeps changing is
    // left alone for four times as long as its last listing took, two seconds at most unless that took longer, so that a big one is not
    // listed over and over.
    if (state->panel.watchDirty && !state->panel.directoryJob) {
        u64 next = state->panel.listStarted + state->panel.listTook + Min(state->panel.listTook * 4, Max(state->panel.listTook, (u64)2000000));
        if (now >= next) {
            state->panel.watchDirty = false;
            Prog_Reload(state);
        } else {
            Prog_WakeAt(state, next);
        }
    }
    return result;
}

// Each frame: the folders the panels show follow what changes in them.
function b32 Prog_BrowserTick(Prog_State *state, u64 now)
{
    b32 result = false;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        result |= Prog__WatchFolder(state, now);
        result |= Prog__TakeFoundSoFar(state);
    }
    Prog_UsePanel(state, state->activePanel);
    return result;
}

// After the commands: what the panels show brought in step with them.
function void Prog_BrowserSettle(Prog_State *state)
{
    Prog_SettleSettingsTab(state);
    // Groups held by a menu or a drag come once they are done, but not while folders are still being measured, whose last measure groups them.
    if (state->panel.sortPending && !Prog_SortByTotals(state) && !state->panel.measureJob) Prog_RegroupByTotals(state);
    // A view of another kind, as a zoom to the icons, shows a tree's nested items or leaves them out.
    if (state->tab.directory.tree && state->tab.treeNested != Prog_TreeShowsNested(state)) Prog_ApplyFilter(state, false);
    // The Types popup lists the active panel's types, the new ones once the listing changes under it.
    if (state->browser.typesOpen) Prog_GatherTypes(state);
    // The folder dropdown closes once its crumb is gone from the path bar, as after going to another folder.
    if (state->browser.filesOpen && !state->panel.loading) {
        String path;
        u64 shownEnd, *ends;
        u32 count = Prog_CrumbEnds(state, &state->frameArena, &path, &shownEnd, &ends);
        // This PC's crumb is there before a drive's.
        b32 there = false;
        if (count && StrIsEqual(state->browser.filesFolder, Prog_ThisPC)) Prog_CrumbStart(state, path, &there);
        for (u32 i = 0; i < count && !there; ++i) there = StrIsEqual(Prog_CrumbFolder(path, ends[i]), state->browser.filesFolder);
        if (!there) Prog_CloseFilesPopup(state);
    }
    Prog_KeepLockedView(state);
}

// Finds the shown folder's audio files whose tags can be written, once for a listing, as the selection is looked at every frame and may be all of a
// huge folder.
function void Prog_FindAudioRows(Prog_State *state)
{
    Prog_Directory *directory = &state->tab.directory;
    if (directory->audioFound) return;
    directory->audioFound = true;
    Scratch scratch = GetScratch();
    u32 *rows = ArenaPushArrayNoZero(scratch.arena, Max(directory->count, (u64)1), u32);
    u64 count = 0;
    for (u64 i = 0; i < directory->count; ++i) {
        String name = directory->entries[i].file.name;
        if (Prog_IsAudio(name) && Prog_AudioTagsWritable(name)) rows[count++] = (u32)i;
    }
    directory->audioCount = count;
    directory->audioRows = count ? ArenaPushArrayNoZero(&state->tab.directoryArena, count, u32) : NULL;
    if (count) MemCopy(directory->audioRows, rows, count * sizeof(u32));
    ReleaseScratch(scratch);
}
