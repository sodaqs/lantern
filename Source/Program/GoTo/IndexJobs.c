// The drive index in the background: the walk of the drives, a slice at a time, its file, the folders listed again, and letting go of it.

// A slice of the walk: the folders `folders`, the index's entries `entries`, of which it lists what it can in its time.
typedef struct Prog__IndexInput {
    String *folders;
    u32 *entries;
    u64 count;
    u64 base;     // how many entries the index had, which the first of those found follows
    u64 room;     // how many more it takes
    String file;  // where what it finds is added, when there is such a place
    b32 restart;  // emptied first, with `folders` as its roots
} Prog__IndexInput;

// What was found inside the first `listed` of the folders, in order, each with the entry of the folder it is in.
typedef struct Prog__IndexFound {
    String *names;
    u32 *parents;
    b8 *flags;
    u64 count;
    u64 listed;
} Prog__IndexFound;

// The lanes take the slice's folders in turn until its time is up, each listing into its own arena, so that every folder taken is listed and the
// ones listed are the first ones, in the order the index takes what they hold.
typedef struct Prog__IndexLanes {
    const Prog__IndexInput *input;
    const P_CancelToken *cancel;
    u64 until;
    atomic_uint_fast64_t next;
    P_DirectoryResult *listings;
    Arena lanes[Prog_WalkLanes];
} Prog__IndexLanes;

function void Prog__IndexLane(void *user, u32 lane)
{
    Prog__IndexLanes *slice = user;
    while (PlatformNowMicroseconds() < slice->until && !P_IsCancelled(slice->cancel)) {
        u64 at = atomic_fetch_add(&slice->next, 1);
        if (at >= slice->input->count) break;
        slice->listings[at] = P_EnumerateDirectory(&slice->lanes[lane], slice->input->folders[at], slice->cancel);
    }
}

// The file grows with every slice, in the order the entries join the index: the roots first, then what each slice found.
function void Prog__IndexAppend(const Prog__IndexInput *input, const Prog__IndexFound *result)
{
    Scratch scratch = GetScratch();
    u64 size = input->restart ? Prog_IndexFileMagic.length : 0;
    for (u32 pass = input->restart ? 0 : 1; pass < 2; ++pass) {
        for (u64 i = 0; i < (pass == 0 ? input->count : result->count); ++i) size += 7 + Min((pass == 0 ? input->folders[i] : result->names[i]).length, (u64)UINT16_MAX);
    }
    u8 *text = ArenaPushArray(scratch.arena, Max(size, (u64)1), u8), *at = text;
    if (input->restart) {
        MemCopy(at, Prog_IndexFileMagic.value, Prog_IndexFileMagic.length);
        at += Prog_IndexFileMagic.length;
    }
    for (u32 pass = input->restart ? 0 : 1; pass < 2; ++pass) {
        for (u64 i = 0; i < (pass == 0 ? input->count : result->count); ++i) {
            String name = pass == 0 ? input->folders[i] : result->names[i];
            u32 parent = pass == 0 ? UINT32_MAX : result->parents[i];
            u16 length = (u16)Min(name.length, (u64)UINT16_MAX);
            MemCopy(at, &parent, sizeof(parent));
            at[4] = pass == 0 ? 0 : (u8)result->flags[i];
            MemCopy(at + 5, &length, sizeof(length));
            MemCopy(at + 7, name.value, length);
            at += 7 + length;
        }
    }
    P_AppendFile(scratch.arena, input->file, StrMake((const char *)text, size), input->restart);
    ReleaseScratch(scratch);
}

// Lists folders for a few dozen milliseconds, several at once, and hands back what is inside them, so that it never holds the workers for long.
function void Prog__IndexRun(P_Job *job)
{
    const Prog__IndexInput *input = job->input;
    Prog__IndexFound *result = job->result = ArenaPushStruct(&job->arena, Prog__IndexFound);
    ArrayStr names = {0};
    Prog_ArrayU32 parents = {0};
    Prog_ArrayFlag flags = {0};
    Prog__IndexLanes slice = { .input = input, .cancel = &job->cancelToken, .until = PlatformNowMicroseconds() + UINT64_C(30000) };
    slice.listings = ArenaPushArray(&job->arena, Max(input->count, (u64)1), P_DirectoryResult);
    u32 lanes = Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes));
    P_RunLanes(lanes, Prog__IndexLane, &slice);
    u64 taken = Min((u64)atomic_load(&slice.next), input->count);
    while (result->listed < taken && !P_IsCancelled(&job->cancelToken)) {
        String folder = input->folders[result->listed];
        const P_DirectoryResult *listing = &slice.listings[result->listed];
        u32 parent = input->entries[result->listed++];
        Scratch scratch = GetScratchEx(&job->arena);
        // A drive's root, where the file system's table can be read, as it can on NTFS with an administrator's rights, gives the whole
        // drive at once, its folders marked as listed; elsewhere its folders are listed one by one.
        P_VolumeTree tree = {0};
        b32 driveRoot = StrIsEqual(Prog_ParentPath(folder), folder);
        if (driveRoot && names.header.count < input->room && P_ReadVolumeTree(&job->arena, folder, input->room - names.header.count, &job->cancelToken, &tree)) {
            u64 first = input->base + names.header.count;
            for (u64 i = 0; i < tree.count; ++i) {
                const P_VolumeEntry *entry = &tree.entries[i];
                b32 directory = entry->folder && !entry->link;
                ArrayPush(&job->arena, names, entry->name);
                ArrayPush(&job->arena, parents, entry->parent == UINT32_MAX ? parent : (u32)(first + entry->parent));
                ArrayPush(&job->arena, flags, (b8)((entry->hidden ? Prog_IndexFlag_Hidden : 0) | (directory ? Prog_IndexFlag_Listed : Prog_IndexFlag_File)));
            }
            ReleaseScratch(scratch);
            continue;
        }
        for (u64 i = 0; i < listing->files.header.count && names.header.count < input->room; ++i) {
            const P_File *file = &listing->files.v[i];
            b32 directory = file->kind == P_FileKind_Directory;
            // Links are not followed, so that the walk ends; a link to a folder is still found by its name.
            if (directory && !file->symbolicLink && P_IsVirtualFolder(Prog_JoinPath(scratch.arena, folder, file->name))) continue;
            ArrayPush(&job->arena, names, StrCopy(&job->arena, file->name));
            ArrayPush(&job->arena, parents, parent);
            ArrayPush(&job->arena, flags, (b8)((file->hidden ? Prog_IndexFlag_Hidden : 0) | (directory && !file->symbolicLink ? 0 : Prog_IndexFlag_File)));
        }
        ReleaseScratch(scratch);
    }
    for (u32 i = 0; i < lanes; ++i) ArenaRelease(&slice.lanes[i]);
    result->names = names.v;
    result->parents = parents.v;
    result->flags = flags.v;
    result->count = names.header.count;
    if (input->file.length && !P_IsCancelled(&job->cancelToken)) Prog__IndexAppend(input, result);
}

function b32 Prog__IndexDone(Prog_State *state, P_Job *job)
{
    const Prog__IndexInput *input = job->input;
    if (state->index.job == job) state->index.job = NULL;
    const Prog__IndexFound *result = job->result;
    if (!result || P_IsCancelled(&job->cancelToken)) return false;
    Prog_Index *index = &state->index.drives;
    // Past the folders listed, and the files between them.
    state->index.at = result->listed < input->count ? input->entries[result->listed] : input->entries[input->count - 1] + (u64)1;
    for (u64 i = 0; i < result->count; ++i) Prog_IndexAdd(index, result->names[i], result->parents[i], (u8)result->flags[i]);
    // Another frame hands out the next slice.
    return true;
}

function void Prog__IndexLoadRun(P_Job *job)
{
    const String *file = job->input;
    Prog_Indexed *result = job->result = ArenaPushStruct(&job->arena, Prog_Indexed);
    // Read whole, as a drive's index runs to many megabytes, past what P_ReadFile takes.
    String text = {0};
    u64 size = 0;
    if (!P_FileSize(*file, &size) || !P_ReadFileAt(&job->arena, *file, 0, size, &text) || text.length < Prog_IndexFileMagic.length ||
        !StrIsEqual(StrFromTo(text, 0, (i64)Prog_IndexFileMagic.length), Prog_IndexFileMagic)) return;
    // Counted first, so that the entries fill arrays of their size. A parent always comes before what is inside it, so anything else means
    // that the file is damaged from there on.
    u64 count = 0;
    b32 sound = true;
    for (u64 at = Prog_IndexFileMagic.length; at < text.length && count < Prog_MaxIndexed && sound;) {
        u32 parent = 0;
        u16 length = 0;
        sound = at + 7 <= text.length;
        if (sound) {
            MemCopy(&parent, text.value + at, sizeof(parent));
            MemCopy(&length, text.value + at + 5, sizeof(length));
            at += 7 + length;
            sound = at <= text.length && (parent == UINT32_MAX || parent < count);
        }
        if (sound) ++count;
    }
    // Whole and written by a walk that ended less than a day ago, it serves as it is, as an index of its own that the folders listed
    // again bring up to date.
    i64 age = P_NowUnix() - P_FileModifiedTime(*file);
    result->fresh = sound && count && age >= 0 && age < Prog_IndexFreshSeconds;
    if (result->fresh) {
        for (u64 at = Prog_IndexFileMagic.length; result->count < count && !P_IsCancelled(&job->cancelToken);) {
            const u8 *entry = (const u8 *)text.value + at;
            u32 parent;
            u16 length;
            MemCopy(&parent, entry, sizeof(parent));
            MemCopy(&length, entry + 5, sizeof(length));
            Prog_IndexAddPacked(&result->whole, entry + 5, parent, entry[4]);
            ++result->count;
            at += 7 + length;
        }
        Prog_IndexLink(&result->whole);
        return;
    }
    result->packed = ArenaPushArray(&job->arena, Max(count, (u64)1), const u8 *);
    result->parents = ArenaPushArray(&job->arena, Max(count, (u64)1), u32);
    result->flags = ArenaPushArray(&job->arena, Max(count, (u64)1), b8);
    for (u64 at = Prog_IndexFileMagic.length; result->count < count;) {
        u32 parent;
        u16 length;
        MemCopy(&parent, text.value + at, sizeof(parent));
        MemCopy(&length, text.value + at + 5, sizeof(length));
        result->parents[result->count] = parent;
        result->flags[result->count] = (b8)text.value[at + 4];
        result->packed[result->count++] = (const u8 *)text.value + at + 5;
        at += 7 + length;
    }
}

function b32 Prog__IndexLoadDone(Prog_State *state, P_Job *job)
{
    if (state->index.loadJob == job) state->index.loadJob = NULL;
    const Prog_Indexed *result = job->result;
    b32 usable = result && result->count && !state->index.done && !P_IsCancelled(&job->cancelToken);
    if (usable && result->fresh && result->whole.count) {
        // A recent one is the index, with no walk. Its names are in the file read, in the job's arena.
        Prog_IndexRelease(&state->index.drives);
        state->index.drives = result->whole;
        state->index.drives.arena = job->arena;
        job->arena = (Arena){0};
        state->index.done = state->index.saved = state->index.known = true;
        // The folders that changed since the file was written.
        for (u64 i = 0; i < state->index.touched.header.count; ++i) Prog_IndexRefresh(state, state->index.touched.v[i]);
        return true;
    }
    if (result) {
        Prog_Index unused = result->whole;
        Prog_IndexRelease(&unused);
    }
    if (!usable) return false;
    // Another is searched while the walk runs, kept in the job's arena, where its names point into the file read.
    Prog_Index *saved = &state->index.last;
    Prog_IndexRelease(saved);
    *saved = (Prog_Index){ .arena = job->arena, .names = result->packed, .parents = result->parents, .flags = (u8 *)result->flags, .count = result->count };
    job->arena = (Arena){0};
    return true;
}

// The walk is done: what it wrote takes the place of the last run's.
function void Prog__IndexFinishRun(P_Job *job)
{
    const String *file = job->input;
    b32 *kept = job->result = ArenaPushStruct(&job->arena, b32);
    *kept = !P_ReplaceFile(&job->arena, StrFormat(&job->arena, "%S.walk", *file), *file).code;
}

function b32 Prog__IndexFinishDone(Prog_State *state, P_Job *job)
{
    state->index.saved = job->result && *(const b32 *)job->result;
    return false;
}

function void Prog__IndexRefreshRun(P_Job *job)
{
    const String *folder = job->input;
    P_DirectoryResult *listing = job->result = ArenaPushStruct(&job->arena, P_DirectoryResult);
    *listing = P_EnumerateDirectory(&job->arena, *folder, &job->cancelToken);
}

function b32 Prog__IndexRefreshDone(Prog_State *state, P_Job *job)
{
    const String *path = job->input;
    const P_DirectoryResult *listing = job->result;
    if (!listing || listing->cancelled || !state->index.done || P_IsCancelled(&job->cancelToken)) return false;
    u32 folder = Prog_IndexFind(&state->index.drives, *path);
    if (folder != UINT32_MAX) Prog_IndexApply(&state->index.drives, folder, listing->files.v, listing->files.header.count);
    return false;
}

global const Prog_JobType Prog_IndexJob = { .name = "Index", .queue = Prog_Queue_Long, .run = Prog__IndexRun, .done = Prog__IndexDone };
global const Prog_JobType Prog_IndexLoadJob = { .name = "IndexLoad", .queue = Prog_Queue_Long, .run = Prog__IndexLoadRun, .done = Prog__IndexLoadDone };
global const Prog_JobType Prog_IndexFinishJob = { .name = "IndexFinish", .queue = Prog_Queue_Quick, .run = Prog__IndexFinishRun, .done = Prog__IndexFinishDone };
global const Prog_JobType Prog_IndexRefreshJob = { .name = "IndexRefresh", .queue = Prog_Queue_Long, .run = Prog__IndexRefreshRun, .done = Prog__IndexRefreshDone };

// Lists the folder at `path` again in a job to bring the finished drive index up to date with it, as a folder shown or changed by a file
// operation is: what has gone from it is left out of searches, and what is new is found.
function void Prog_IndexRefresh(Prog_State *state, String path)
{
    String archive = {0}, inner = {0};
    if (!state->index.known || !path.length || P_IsServerPath(path) || Prog_InArchive(path, &archive, &inner) || StrIsEqual(path, Prog_ThisPC) || P_IsTrashFolder(path)) return;
    // Noted for the index read again from its file, the newest last.
    b32 noted = false;
    for (u64 i = 0; i < state->index.touched.header.count && !noted; ++i) noted = StrIsEqual(state->index.touched.v[i], path);
    if (!noted) {
        if (state->index.touched.header.count >= Prog_MaxIndexTouched) {
            Arena newer = {0};
            ArrayStr kept = {0};
            for (u64 i = Prog_MaxIndexTouched / 2; i < state->index.touched.header.count; ++i) ArrayPush(&newer, kept, StrCopy(&newer, state->index.touched.v[i]));
            ArenaRelease(&state->index.touchedArena);
            state->index.touchedArena = newer;
            state->index.touched = kept;
        }
        ArrayPush(&state->index.touchedArena, state->index.touched, StrCopy(&state->index.touchedArena, path));
    }
    if (!state->index.done || !state->index.drives.firstChild) return;
    P_Job *job = Prog_JobCreate(state, &Prog_IndexRefreshJob, Prog_JobOwner_Window);
    String *folder = job->input = ArenaPushStruct(&job->arena, String);
    *folder = StrCopy(&job->arena, path);
    P_JobSubmit(job);
}

// Lets go of the drive index once it has not been searched for a while, when it can be read back from its file: a few million items take a couple
// of hundred megabytes. An agent's searches find what is in it without waiting for it, so it stays while they can come.
function void Prog__RestIndex(Prog_State *state, u64 now)
{
    b32 rests = state->index.done && state->index.saved && !state->index.job && !state->index.loadJob && !state->window.mcpWanted && !(state->goTo.drives && Prog_GoToShows(state));
    if (!rests) {
        state->index.idle = 0;
        return;
    }
    if (!state->index.idle) state->index.idle = now;
    if (now - state->index.idle < Prog_IndexIdleMicroseconds) {
        Prog_WakeAt(state, state->index.idle + Prog_IndexIdleMicroseconds);
        return;
    }
    Prog_IndexRelease(&state->index.drives);
    Prog_IndexRelease(&state->index.last);
    // What Go To found last is gathered anew, and its next search of the drives reads the index again.
    ArenaRelease(&state->goTo.foundArena);
    state->goTo.pool = NULL;
    state->goTo.drives = state->index.started = state->index.done = state->index.saved = false;
    state->index.at = state->index.idle = 0;
}

// The index starts from the drives the first time Go To searches them, Alt+E, and walks on a slice at a time, while the last run's is
// read to search meanwhile; a walk of every drive would take the disk and the processor from everything else for minutes.
function void Prog__StartIndex(Prog_State *state)
{
    state->index.started = true;
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) {
        String root = state->sidebar.drives.v[i].path;
        if (!root.length) continue;
        Prog_IndexAdd(&state->index.drives, root, UINT32_MAX, 0);
    }
    if (state->cacheDirectory.length) {
        P_Job *job = Prog_JobCreate(state, &Prog_IndexLoadJob, Prog_JobOwner_Window);
        String *file = job->input = ArenaPushStruct(&job->arena, String);
        *file = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
        state->index.loadJob = job;
        P_JobSubmit(job);
    }
}

// Hands out the next slice of the walk, or once nothing is left to list ends it.
function void Prog__WalkOn(Prog_State *state)
{
    Prog_Index *index = &state->index.drives;
    // The next folders to list, past the files among them.
    u32 batch[4096];
    u64 batchCount = 0, at = state->index.at;
    for (; at < index->count && batchCount < CArrayCount(batch); ++at) {
        if (!(index->flags[at] & (Prog_IndexFlag_File | Prog_IndexFlag_Listed))) batch[batchCount++] = (u32)at;
    }
    state->index.at = batchCount ? batch[0] : at;
    if (!batchCount || index->count >= Prog_MaxIndexed) {
        state->index.done = state->index.known = true;
        state->index.saved = false;
        ArenaRelease(&state->index.touchedArena);
        state->index.touched = (ArrayStr){0};
        Prog_IndexLink(index);
        // The walk replaces the last run's, on disk too.
        Prog_IndexRelease(&state->index.last);
        if (state->cacheDirectory.length) {
            P_Job *job = Prog_JobCreate(state, &Prog_IndexFinishJob, Prog_JobOwner_Window);
            String *file = job->input = ArenaPushStruct(&job->arena, String);
            *file = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
            P_JobSubmit(job);
        }
        return;
    }
    P_Job *job = Prog_JobCreate(state, &Prog_IndexJob, Prog_JobOwner_Window);
    Prog__IndexInput *input = job->input = ArenaPushStruct(&job->arena, Prog__IndexInput);
    input->count = batchCount;
    input->folders = ArenaPushArray(&job->arena, batchCount, String);
    input->entries = ArenaPushArray(&job->arena, batchCount, u32);
    for (u64 i = 0; i < batchCount; ++i) {
        input->entries[i] = batch[i];
        input->folders[i] = Prog_IndexPath(&job->arena, index, batch[i]);
    }
    input->room = Prog_MaxIndexed - index->count;
    input->base = index->count;
    input->restart = batch[0] == 0;
    if (state->cacheDirectory.length) input->file = StrFormat(&job->arena, "%S.walk", Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile));
    state->index.job = job;
    P_JobSubmit(job);
}

function void Prog_GoToTick(Prog_State *state, u64 now)
{
    if (!state->index.started && state->goTo.drives && state->sidebar.drives.header.count) Prog__StartIndex(state);
    // The index waits while a panel walks a tree, which wants the disk to itself.
    if (state->index.started && !state->index.done && !state->index.job && !state->index.loadJob && !Prog_AnyWalking(state)) Prog__WalkOn(state);
    Prog__RestIndex(state, now);
}
