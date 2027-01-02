// The torrents under way and waiting, kept for the next start.

// Notes the download of the .torrent at `path`, with the files `selection` chooses, in place of its line when it has one; without `keep`, drops
// its line.
function void Prog_NoteTorrent(Prog_State *state, String path, String selection, b32 keep)
{
    Scratch scratch = GetScratch();
    String *lines = ArenaPushArray(scratch.arena, state->torrents.v.header.count + 1, String);
    u64 count = 0;
    b32 had = false;
    for (u64 i = 0; i < state->torrents.v.header.count; ++i) {
        String line = state->torrents.v.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (StrIsEqual(StrFromTo(line, 0, (i64)tab.value), path)) had = true;
        else lines[count++] = line;
    }
    if (keep) lines[count++] = StrFormat(scratch.arena, "%S\t%S", path, selection);
    if (keep || had) {
        Prog_SetList(&state->torrents.arena, &state->torrents.v, lines, count);
        Prog_SaveList(state, Prog_TorrentsFile, state->torrents.v);
    }
    ReleaseScratch(scratch);
}

// Whether the download of the .torrent `path` with the files `selection` chooses took every file in it.
function b32 Prog_TorrentWhole(String path, String selection)
{
    Scratch scratch = GetScratch();
    String bytes = {0};
    Prog_TorrentInfo info = {0};
    b32 result = P_ReadFile(scratch.arena, path, &bytes) && Prog_ReadTorrent(scratch.arena, bytes, &info);
    if (result) {
        b8 *skip = ArenaPushArray(scratch.arena, Max(info.fileCount, 1u), b8);
        Prog_TorrentSkip(selection, &info, skip);
        for (u32 i = 0; i < info.fileCount; ++i) result &= info.files[i].pad || !skip[i];
    }
    ReleaseScratch(scratch);
    return result;
}

// How far the files of the .torrent `torrent` are, `sizes` long, by what the file `resume` keeps of its download.
typedef struct Prog__TorrentProgressInput {
    String torrent;
    String resume;
    String *files;
    u64 *sizes;
    u64 count;
} Prog__TorrentProgressInput;

// How far a torrent's files are, read off the disk: while its download is under way, their bytes done by the pieces Aria2 Next keeps as there,
// else which of them are there at all, as once the download is done.
typedef struct Prog__TorrentProgress {
    u64 *done;
    b8 *exists;
    b32 under;
} Prog__TorrentProgress;

function void Prog__TorrentProgressRun(P_Job *job)
{
    const Prog__TorrentProgressInput *input = job->input;
    Prog__TorrentProgress *result = job->result = ArenaPushStruct(&job->arena, Prog__TorrentProgress);
    result->done = ArenaPushArray(&job->arena, input->count + 1, u64);
    result->exists = ArenaPushArray(&job->arena, input->count + 1, b8);
    String resume = {0};
    result->under = input->resume.length && P_ReadFile(&job->arena, input->resume, &resume) && Prog_TorrentResumeDone(resume, input->sizes, input->count, result->done);
    for (u64 i = 0; !result->under && i < input->count; ++i) result->exists[i] = (b8)P_PathExists(input->files[i]);
}

function b32 Prog__TorrentProgressDone(Prog_State *state, P_Job *job)
{
    const Prog__TorrentProgressInput *input = job->input;
    if (state->torrents.progressJob == job) state->torrents.progressJob = NULL;
    // For the torrent the inspector still shows: by its download under way, else whole where its files are there, of those ticked, as
    // an earlier choice may have left pieces of the others; unknown while none of them is.
    const Prog__TorrentProgress *result = job->result;
    u32 count = state->torrent.info.fileCount;
    if (result && StrIsEqual(input->torrent, state->preview.path) && count == input->count && state->torrent.skip) {
        b32 any = result->under;
        for (u32 i = 0; !any && i < count; ++i) any = result->exists[i] && !state->torrent.info.files[i].pad;
        if (any && !state->torrent.done) state->torrent.done = ArenaPushArray(&state->preview.arena, count, u64);
        for (u32 i = 0; any && i < count; ++i) {
            state->torrent.done[i] = result->under ? result->done[i] : result->exists[i] && !state->torrent.skip[i] ? state->torrent.info.files[i].size : 0;
        }
        return true;
    }
    return false;
}

global const Prog_JobType Prog_TorrentProgressJob = { .name = "TorrentProgress", .queue = Prog_Queue_Quick, .run = Prog__TorrentProgressRun, .done = Prog__TorrentProgressDone };

// Asks how far the files of the torrent the active inspector shows are: once it shows them, every two seconds while its download runs, and
// once more after.
function void Prog_TorrentsTick(Prog_State *state)
{
    if (!state->preview.shown || !state->torrent.info.fileCount || !state->torrent.skip || state->torrents.progressJob) return;
    u64 now = PlatformNowMicroseconds(), next = state->torrents.progressAt + 2000000;
    b32 running = Prog_TorrentSlot(state, state->preview.path) != UINT32_MAX;
    if (state->torrent.read && (!running || now < next)) {
        if (running) Prog_WakeAt(state, next);
        return;
    }
    const Prog_TorrentInfo *torrent = &state->torrent.info;
    P_Job *job = Prog_JobCreate(state, &Prog_TorrentProgressJob, Prog_JobOwner_Window);
    Prog__TorrentProgressInput *input = job->input = ArenaPushStruct(&job->arena, Prog__TorrentProgressInput);
    input->torrent = StrCopy(&job->arena, state->preview.path);
    // What it downloads to is beside it: a folder of its name, or the one file of a single file's torrent.
    String folder = Prog_ParentPath(state->preview.path);
    input->resume = Prog_TorrentResume(&job->arena, state->cacheDirectory, state->preview.path);
    input->files = ArenaPushArray(&job->arena, torrent->fileCount, String);
    input->sizes = ArenaPushArray(&job->arena, torrent->fileCount, u64);
    input->count = torrent->fileCount;
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        input->files[i] = Prog_TorrentFilePath(&job->arena, torrent, folder, i);
        input->sizes[i] = torrent->files[i].size;
    }
    state->torrents.progressJob = job;
    state->torrents.progressAt = now;
    state->torrent.read = true;
    P_JobSubmit(job);
    if (running) Prog_WakeAt(state, now + 2000000);
}

// The transfer slot downloading the .torrent at `path`, UINT32_MAX for none.
function u32 Prog_TorrentSlot(const Prog_State *state, String path)
{
    u64 hash = MapHashBytes(path.value, path.length);
    for (u32 i = Prog_MaxTransfers; i < Prog_TransferSlots; ++i) if (state->files.transfers[i].job && state->files.transfers[i].sourceHash == hash) return i;
    return UINT32_MAX;
}

// Where the .torrent at `path` is among Torrents.conf's lines while it waits for a slot, UINT64_MAX while it downloads or is not there.
function u64 Prog_TorrentWaiting(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->torrents.v.header.count; ++i) {
        String line = state->torrents.v.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (StrIsEqual(StrFromTo(line, 0, (i64)tab.value), path)) return Prog_TorrentSlot(state, path) == UINT32_MAX ? i : UINT64_MAX;
    }
    return UINT64_MAX;
}

// Starts the torrents waiting in Torrents.conf, in its order, while there are free slots; one whose .torrent is gone is dropped.
function void Prog__StartWaitingTorrents(Prog_State *state)
{
    Scratch scratch = GetScratch();
    u64 count = state->torrents.v.header.count;
    String *lines = ArenaPushArray(scratch.arena, count + 1, String);
    for (u64 i = 0; i < count; ++i) lines[i] = StrCopy(scratch.arena, state->torrents.v.v[i]);
    for (u64 i = 0; i < count; ++i) {
        Index tab = StrIndexChar(lines[i], '\t', SSF_CountOnFail);
        String path = StrFromTo(lines[i], 0, (i64)tab.value), selection = StrFrom(lines[i], Min(tab.value + 1, lines[i].length));
        if (Prog_TorrentSlot(state, path) != UINT32_MAX) continue;
        b32 free = false;
        for (u32 s = Prog_MaxTransfers; s < Prog_TransferSlots; ++s) free |= !state->files.transfers[s].job;
        if (!free) break;
        if (!P_PathExists(path)) {
            Prog_NoteTorrent(state, path, (String){0}, false);
            continue;
        }
        Prog_Transfer *transfer = Prog_StartTransfer(state, Prog_TransferOp_Torrent, &path, 1, Prog_ParentPath(path), selection);
        if (transfer) transfer->sourceHash = MapHashBytes(path.value, path.length);
    }
    ReleaseScratch(scratch);
}

// Downloads the .torrent file at `path` beside itself with Aria2 Next, the files `selection` chooses, unless its download is under way: noted
// last in Torrents.conf, which the next run starts again until it is over, it starts once a slot is free.
function void Prog__StartTorrent(Prog_State *state, String path, String selection)
{
    if (Prog_TorrentSlot(state, path) != UINT32_MAX) return;
    // Copied first, as noting it replaces the list it may come from.
    path = StrCopy(&state->frameArena, path);
    selection = StrCopy(&state->frameArena, selection);
    Prog_NoteTorrent(state, path, selection, true);
    Prog__StartWaitingTorrents(state);
}

// Downloads the .torrent file at `path`: the files ticked in the inspector while it shows this torrent, else those its download last chose,
// else all of them; with none ticked, nothing.
function void Prog_DownloadTorrentFile(Prog_State *state, String path)
{
    String selection = Prog_SavedSelection(state, path);
    if (state->torrent.info.fileCount && state->torrent.skip && StrIsEqual(path, state->preview.path)) {
        b32 any = false;
        for (u32 i = 0; i < state->torrent.info.fileCount; ++i) any |= !state->torrent.skip[i] && !state->torrent.info.files[i].pad;
        if (!any) return;
        selection = Prog_TorrentSelection(&state->frameArena, &state->torrent.info, state->torrent.skip);
    }
    Prog__StartTorrent(state, path, selection);
}

// The download of the .torrent at `path` is over, done, failed or stopped: the next run does not start it again, as it does one a quit cut short,
// and the next one waiting takes its slot.
function void Prog_TorrentOver(Prog_State *state, String path)
{
    Prog_NoteTorrent(state, path, (String){0}, false);
    Prog__StartWaitingTorrents(state);
}

// What is left to do for it where its panel is still open, `finished` saying that the files `selection` chose are all down.
function void Prog_TorrentDone(Prog_State *state, String path, String selection, b32 finished)
{
    // Its files are read once more, to show what it left.
    if (StrIsEqual(state->preview.path, path)) state->torrent.read = false;
    // One downloaded whole goes to the bin when the settings say so, as nothing more comes from it; the bin gives it back.
    if (finished && state->options.deleteFinishedTorrents && Prog_TorrentWhole(path, selection)) Prog_TrashPaths(state, &path, 1, Prog_ParentPath(path));
}

function void Prog_ResumeTorrents(Prog_State *state)
{
    Prog__StartWaitingTorrents(state);
}

// The .torrent at `path` shows in the inspector: its files are kept in `arena`, ticked as its download last chose them, or all of them.
function void Prog_TakeTorrent(Prog_State *state, Arena *arena, String path, const Prog_TorrentInfo *torrent)
{
    state->torrent.info = (Prog_TorrentInfo){ .name = StrCopy(arena, torrent->name), .size = torrent->size, .fileCount = torrent->fileCount };
    state->torrent.info.files = ArenaPushArray(arena, torrent->fileCount, Prog_TorrentFile);
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        state->torrent.info.files[i] = torrent->files[i];
        state->torrent.info.files[i].path = StrCopy(arena, torrent->files[i].path);
    }
    state->torrent.skip = ArenaPushArray(arena, torrent->fileCount, b8);
    Prog_TorrentSkip(Prog_SavedSelection(state, path), &state->torrent.info, state->torrent.skip);
}

// The inspector shows another item, whose arena takes the place of the one the .torrent's files were in.
function void Prog_ForgetTorrent(Prog_State *state) { state->torrent = (Prog_TorrentTab){0}; }
