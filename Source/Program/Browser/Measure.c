// How much is in each folder of a listing, counted in lanes of their own.

// The rows found so far, as a listing of their own handed to the window. What each lane has found is read under the lock; an array that grows
// afterwards moves on and leaves the part read here in place.
function void Prog__WalkPartial(Prog__Walk *walk)
{
    u64 started = PlatformNowMicroseconds();
    P_File *found[Prog_WalkLanes];
    u64 counts[Prog_WalkLanes], total = walk->top.header.count;
    P_MutexLock(&walk->mutex);
    for (u32 i = 0; i < Prog_WalkLanes; ++i) {
        found[i] = walk->lanes[i].found.v;
        counts[i] = walk->lanes[i].found.header.count;
        total += counts[i];
    }
    P_MutexUnlock(&walk->mutex);
    Arena arena = {0}, drafts = {0};
    P_FileArray all = {0};
    ArrayReserve(&drafts, all, Max(total, (u64)1));
    for (u64 i = 0; i < walk->top.header.count; ++i) ArrayPush(&drafts, all, walk->top.v[i]);
    for (u32 lane = 0; lane < Prog_WalkLanes; ++lane) {
        for (u64 i = 0; i < counts[lane]; ++i) ArrayPush(&drafts, all, found[lane][i]);
    }
    Prog_Directory listed = *walk->base;
    listed.path = StrCopy(&arena, walk->base->path);
    Prog__FillListing(&arena, &drafts, walk->input, all, &listed, walk->cancel);
    ArenaRelease(&drafts);
    Prog_Partial *partial = walk->input->partial;
    P_MutexLock(&partial->mutex);
    if (partial->ready) ArenaRelease(&partial->arena);
    partial->arena = arena;
    partial->directory = listed;
    partial->ready = !listed.cancelled;
    if (listed.cancelled) ArenaRelease(&partial->arena);
    P_MutexUnlock(&partial->mutex);
    // Each one takes longer than the last, so they come further apart as the tree grows, and the walk keeps most of the time.
    u64 now = PlatformNowMicroseconds();
    walk->nextPartial = now + Max(UINT64_C(250000), 3 * (now - started));
}

function void Prog__WalkLane(void *user, u32 index)
{
    Prog__Walk *walk = user;
    Arena *arena = &walk->lanes[index].arena;
    for (;;) {
        P_MutexLock(&walk->mutex);
        // Waits while the stack is empty but a lane that is listing may still fill it.
        while (!walk->pending.header.count && walk->busy && !P_IsCancelled(walk->cancel)) P_ConditionWait(&walk->condition, &walk->mutex);
        if (!walk->pending.header.count || P_IsCancelled(walk->cancel)) {
            P_ConditionBroadcast(&walk->condition);
            P_MutexUnlock(&walk->mutex);
            break;
        }
        String folder = walk->pending.v[--walk->pending.header.count];
        ++walk->busy;
        P_MutexUnlock(&walk->mutex);
        P_DirectoryResult inside = {0};
        Scratch scratch = GetScratchEx(arena);
        ProfileScope("WalkList") inside = P_EnumerateDirectory(scratch.arena, Prog_JoinPath(scratch.arena, walk->input->path, folder), walk->cancel);
        ArrayStr below = {0};
        for (u64 i = 0; i < inside.files.header.count; ++i) {
            P_File *file = &inside.files.v[i];
            file->name = StrFormat(arena, "%S/%S", folder, file->name);
            if (file->kind == P_FileKind_Directory && !file->symbolicLink && (!file->hidden || walk->input->showHidden)) ArrayPush(scratch.arena, below, file->name);
        }
        Prog__CountFound(walk->input, inside.files.v, inside.files.header.count);
        P_MutexLock(&walk->mutex);
        for (u64 i = 0; i < inside.files.header.count; ++i) ArrayPush(arena, walk->lanes[index].found, inside.files.v[i]);
        for (u64 i = 0; i < below.header.count; ++i) ArrayPush(&walk->arena, walk->pending, below.v[i]);
        --walk->busy;
        P_ConditionBroadcast(&walk->condition);
        P_MutexUnlock(&walk->mutex);
        ReleaseScratch(scratch);
        if (index == 0 && walk->input->partial && PlatformNowMicroseconds() >= walk->nextPartial) Prog__WalkPartial(walk);
    }
}

// Notes that a name of the file `id` lists `bytes`, returning how many of them to count: all of them the first time, then only what they are
// past the most counted for it.
function u64 Prog_SeenBytes(Arena *arena, Prog_SeenFiles *seen, P_FileId id, u64 bytes)
{
    u64 *counted = MapGetPtrNull(*seen, id);
    if (!counted) {
        MapPut(arena, *seen, id, bytes);
        return bytes;
    }
    u64 more = bytes > *counted ? bytes - *counted : 0;
    *counted = Max(*counted, bytes);
    return more;
}

// A measure of several folders' trees at once, sharing the lanes:
// each lane lists one folder at a time, adds what it holds to its tree's totals and leaves its subfolders for whichever lane is free next.
// Each tree keeps its own stack of folders to list, and the lanes take from the trees in turn, so that small trees finish while a big one is walked.
typedef struct Prog__Measure {
    Prog_TreeTotals *trees;
    const P_CancelToken *cancel;
    P_Mutex mutex;
    P_Condition condition;
    Arena arena;      // the stacks and the turn, whose paths live in the lanes' arenas
    ArrayStr *stacks; // by tree
    u32 *turn;        // the trees with folders on their stacks
    b8 *inTurn;
    b8 *started;      // its own folder has been taken, so later ones are its subfolders
    Prog_Seen seen;        // by tree
    u32 turnCount, next;
    u64 waiting;      // folders on all the stacks
    u32 busy;
    Arena lanes[Prog_WalkLanes];
    Arena linkedLanes[Prog_WalkLanes];  // a folder's files for the walk to count once, cleared for the next
} Prog__Measure;

function void Prog__MeasureLane(void *user, u32 index)
{
    Prog__Measure *walk = user;
    Arena *arena = &walk->lanes[index];
    for (;;) {
        P_MutexLock(&walk->mutex);
        while (!walk->waiting && walk->busy && !P_IsCancelled(walk->cancel)) P_ConditionWait(&walk->condition, &walk->mutex);
        if (!walk->waiting || P_IsCancelled(walk->cancel)) {
            P_ConditionBroadcast(&walk->condition);
            P_MutexUnlock(&walk->mutex);
            break;
        }
        // The next tree in turn gives its newest folder; a tree whose stack empties leaves the turn until it gets more.
        walk->next %= walk->turnCount;
        u32 at = walk->next, which = walk->turn[at];
        ArrayStr *stack = &walk->stacks[which];
        String path = stack->v[--stack->header.count];
        --walk->waiting;
        if (stack->header.count) {
            ++walk->next;
        } else {
            walk->turn[at] = walk->turn[--walk->turnCount];
            walk->inTurn[which] = false;
        }
        b32 root = !walk->started[which];
        walk->started[which] = true;
        ++walk->busy;
        P_MutexUnlock(&walk->mutex);
        P_DirectoryTotals counted = {0};
        ArrayStr below = {0};
        P_LinkedFiles linked = {0};
        ArenaClear(&walk->linkedLanes[index]);
        b32 read = P_CountFolder(arena, path, &counted, &below, &walk->linkedLanes[index], &linked);
        Prog_TreeTotals *tree = &walk->trees[which];
        if (!read && root) atomic_store(&tree->failed, true);
        atomic_fetch_add(&tree->folders, counted.folders);
        atomic_fetch_add(&tree->files, counted.files);
        atomic_fetch_add(&tree->bytes, counted.bytes);
        if (linked.header.count) {
            u64 more = 0;
            P_MutexLock(&walk->seen.mutex);
            for (u64 i = 0; i < linked.header.count; ++i) more += Prog_SeenBytes(&walk->seen.arena, &walk->seen.trees[which], linked.v[i].id, linked.v[i].bytes);
            P_MutexUnlock(&walk->seen.mutex);
            atomic_fetch_add(&tree->bytes, more);
        }
        P_MutexLock(&walk->mutex);
        for (u64 i = 0; i < below.header.count; ++i) ArrayPush(&walk->arena, *stack, below.v[i]);
        if (below.header.count && !walk->inTurn[which]) {
            walk->turn[walk->turnCount++] = which;
            walk->inTurn[which] = true;
        }
        walk->waiting += below.header.count;
        // Its subfolders are left to list in its place.
        atomic_fetch_add(&tree->pending, below.header.count);
        atomic_fetch_sub(&tree->pending, 1);
        --walk->busy;
        P_ConditionBroadcast(&walk->condition);
        P_MutexUnlock(&walk->mutex);
    }
}

// Measures the trees below `paths` into `trees`, `count` of each, which start zeroed; returns false when cancelled.
function b32 Prog_MeasureTrees(const String *paths, u64 count, Prog_TreeTotals *trees, const P_CancelToken *cancel)
{
    Prog__Measure walk = { .trees = trees, .cancel = cancel };
    if (!P_MutexInit(&walk.mutex)) return false;
    if (!P_ConditionInit(&walk.condition)) {
        P_MutexRelease(&walk.mutex);
        return false;
    }
    if (!P_MutexInit(&walk.seen.mutex)) {
        P_ConditionRelease(&walk.condition);
        P_MutexRelease(&walk.mutex);
        return false;
    }
    u64 room = Max(count, (u64)1);
    walk.stacks = ArenaPushArray(&walk.arena, room, ArrayStr);
    walk.turn = ArenaPushArray(&walk.arena, room, u32);
    walk.inTurn = ArenaPushArray(&walk.arena, room, b8);
    walk.started = ArenaPushArray(&walk.arena, room, b8);
    walk.seen.trees = ArenaPushArray(&walk.arena, room, Prog_SeenFiles);
    for (u64 i = 0; i < count; ++i) {
        atomic_store(&trees[i].pending, 1);
        ArrayPush(&walk.arena, walk.stacks[i], paths[i]);
        walk.turn[walk.turnCount++] = (u32)i;
        walk.inTurn[i] = true;
    }
    walk.waiting = count;
    u32 lanes = Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes));
    P_RunLanes(lanes, Prog__MeasureLane, &walk);
    for (u32 i = 0; i < lanes; ++i) ArenaRelease(&walk.lanes[i]), ArenaRelease(&walk.linkedLanes[i]);
    ArenaRelease(&walk.arena);
    ArenaRelease(&walk.seen.arena);
    P_MutexRelease(&walk.seen.mutex);
    P_ConditionRelease(&walk.condition);
    P_MutexRelease(&walk.mutex);
    return !P_IsCancelled(cancel);
}

// A tree's totals, complete when it was measured to the end.
function P_DirectoryTotals Prog_TreeTotalsTaken(Prog_TreeTotals *tree, b32 finished)
{
    return (P_DirectoryTotals){ atomic_load(&tree->folders), atomic_load(&tree->files), atomic_load(&tree->bytes), finished && !atomic_load(&tree->failed) };
}

// Adds `count` more found items to what the listing shows while it works.
function void Prog__CountFound(Prog_ListInput *input, const P_File *files, u64 count)
{
    u64 folders = 0, shownFolders = 0, shownFiles = 0;
    for (u64 i = 0; i < count; ++i) {
        b32 folder = files[i].kind == P_FileKind_Directory, shown = !files[i].hidden || input->showHidden;
        folders += folder ? 1 : 0;
        shownFolders += folder && shown ? 1 : 0;
        shownFiles += !folder && shown ? 1 : 0;
    }
    atomic_fetch_add(&input->foundFolders, folders);
    atomic_fetch_add(&input->foundFiles, count - folders);
    atomic_fetch_add(&input->shownFolders, shownFolders);
    atomic_fetch_add(&input->shownFiles, shownFiles);
}

// Whether the settings have the shown folder's subfolders measured, on its kind of drive.
function b32 Prog_MeasuresFolders(const Prog_State *state)
{
    if (state->options.noFolderSizes) return false;
    switch (state->tab.directory.driveKind) {
        case P_DriveKind_Spinning: return state->options.folderSizesSpinning;
        case P_DriveKind_Network: return state->options.folderSizesNetwork;
        default: return !state->options.noFolderSizesSolidState;
    }
}

typedef struct Prog__Measured {
    P_DirectoryTotals *totals;  // for the first `count` of the folders asked for
    u64 count;
} Prog__Measured;

function void Prog__MeasureRun(P_Job *job)
{
    const Prog__MeasureInput *input = job->input;
    Prog__Measured *result = job->result = ArenaPushStruct(&job->arena, Prog__Measured);
    result->totals = ArenaPushArray(&job->arena, Max(input->count, (u64)1), P_DirectoryTotals);
    // All of them at once, so that small ones are done while a big one is still walked, and their rows show the totals so far meanwhile.
    String *paths = ArenaPushArray(&job->arena, Max(input->count, (u64)1), String);
    for (u64 i = 0; i < input->count; ++i) paths[i] = Prog_JoinPath(&job->arena, input->folder, input->names[i]);
    b32 finished = false;
    ProfileScope("MeasureTrees") finished = Prog_MeasureTrees(paths, input->count, input->trees, &job->cancelToken);
    if (!finished) return;
    for (u64 i = 0; i < input->count; ++i) result->totals[i] = Prog_TreeTotalsTaken(&input->trees[i], true);
    result->count = input->count;
}

function b32 Prog__MeasureDone(Prog_State *state, P_Job *job)
{
    const Prog__MeasureInput *input = job->input;
    const Prog__Measured *result = job->result;
    if (state->panel.measureJob == job) state->panel.measureJob = NULL;
    b32 took = result && StrIsEqual(input->folder, state->tab.directory.path) && !P_IsCancelled(&job->cancelToken), refiltered = false;
    if (took) {
        // A refresh may have replaced the listing while the job ran.
        b32 sameListing = input->listing == state->panel.listing;
        struct { MapHeader header; struct { String key; u64 value; } *v; } rows = {0};
        if (!sameListing) {
            for (u64 i = 0; i < state->tab.directory.count; ++i) MapsPut(&state->frameArena, rows, state->tab.directory.entries[i].file.name, i + 1);
        }
        for (u64 i = 0; i < result->count; ++i) {
            u64 row = sameListing ? input->rows[i] : MapsGet(rows, u64, input->names[i]) - 1;
            if (row >= state->tab.directory.count || state->tab.directory.entries[row].file.kind != P_FileKind_Directory) continue;
            Prog_Entry *entry = &state->tab.directory.entries[row];
            entry->measured = true;
            entry->remeasure = false;
            entry->folders = result->totals[i].folders;
            entry->files = result->totals[i].files;
            entry->bytes = result->totals[i].bytes;
            // Kept for the next time the folder is shown.
            if (state->browser.sizes.header.count >= Prog_MaxCachedSizes) {
                ArenaClear(&state->browser.sizeArena);
                state->browser.sizes = (Prog_SizeMap){0};
            }
            String path = Prog_JoinPath(&state->frameArena, input->folder, input->names[i]);
            P_DirectoryTotals *known = MapsGetPtrNull(state->browser.sizes, path);
            if (known) *known = result->totals[i];
            else MapsPut(&state->browser.sizeArena, state->browser.sizes, StrCopy(&state->browser.sizeArena, path), result->totals[i]);
        }
        refiltered = Prog_SortByTotals(state);
    }
    Prog_MeasureFolders(state);
    // Groups by the totals take the folders out of Unknown once all are measured, rather than moving rows at every batch, unless the sort just grouped them.
    if (took && !state->panel.measureJob && !refiltered) Prog_RegroupByTotals(state);
    return took;
}

global const Prog_JobType Prog_MeasureJob = { .name = "Measure", .queue = Prog_Queue_Long, .run = Prog__MeasureRun, .done = Prog__MeasureDone };

// Measures the shown folder's subfolders that have no totals yet, one job at a time; when the settings measure none, only those asked for again.
function void Prog_MeasureFolders(Prog_State *state)
{
    if (state->opening) return;
    b32 all = Prog_MeasuresFolders(state);
    // Drives are not walked to be measured, the bin knows its folders' sizes, and an archive's folders are not on disk.
    if (StrIsEqual(state->tab.directory.path, Prog_ThisPC) || P_IsTrashFolder(state->tab.directory.path) || state->tab.directory.archive) return;
    // Not while a walk through the whole tree is on its way, which counts them itself.
    if (state->panel.measureJob || (state->panel.directoryJob && ((Prog_ListInput *)state->panel.directoryJob->input)->expanded)) return;
    u64 count = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        count += entry->file.kind == P_FileKind_Directory && (all ? !entry->measured || entry->remeasure : entry->remeasure);
    }
    if (!count) return;
    P_Job *job = Prog_JobCreate(state, &Prog_MeasureJob, Prog_PanelId(state));
    Prog__MeasureInput *input = job->input = ArenaPushStruct(&job->arena, Prog__MeasureInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->listing = state->panel.listing;
    input->trees = ArenaPushArray(&job->arena, count, Prog_TreeTotals);
    input->names = ArenaPushArray(&job->arena, count, String);
    input->rows = ArenaPushArray(&job->arena, count, u64);
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        if (entry->file.kind != P_FileKind_Directory || (all ? entry->measured && !entry->remeasure : !entry->remeasure)) continue;
        input->names[input->count] = StrCopy(&job->arena, entry->file.name);
        input->rows[input->count++] = i;
    }
    state->panel.measureJob = job;
    P_JobSubmit(job);
}

function b32 Prog_AnyMeasuring(const Prog_State *state)
{
    b32 result = state->panel.measureJob != NULL;
    for (u32 i = 0; i < state->panelCount; ++i) result |= i != state->currentPanel && state->panels[i].panel.measureJob != NULL;
    return result;
}
