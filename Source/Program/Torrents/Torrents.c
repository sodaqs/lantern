// The torrents under way and waiting, kept for the next start.

// Notes the download of the .torrent at `path`, with the files `selection` chooses, in place of its line when it has one; without `keep`, drops
// its line.
function void Prog_NoteTorrent(Prog_State *state, String path, String selection, b32 keep)
{
    Scratch scratch = GetScratch();
    String *lines = ArenaPushArray(scratch.arena, state->torrents.header.count + 1, String);
    u64 count = 0;
    b32 had = false;
    for (u64 i = 0; i < state->torrents.header.count; ++i) {
        String line = state->torrents.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (StrIsEqual(StrFromTo(line, 0, (i64)tab.value), path)) had = true;
        else lines[count++] = line;
    }
    if (keep) lines[count++] = StrFormat(scratch.arena, "%S\t%S", path, selection);
    if (keep || had) {
        Prog_SetList(&state->torrentArena, &state->torrents, lines, count);
        Prog_SaveList(state, Prog_TorrentsFile, state->torrents);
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

// Asks how far the files of the torrent the active inspector shows are: once it shows them, every two seconds while its download runs, and
// once more after.
function void Prog_PollTorrentProgress(Prog_State *state)
{
    if (!state->previewShown || !state->torrent.fileCount || !state->torrentSkip || state->torrentProgressJob) return;
    u64 now = PlatformNowMicroseconds(), next = state->torrentProgressAt + 2000000;
    b32 running = Prog_TorrentSlot(state, state->previewPath) != UINT32_MAX;
    if (state->torrentRead && (!running || now < next)) {
        if (running) Prog_WakeAt(state, next);
        return;
    }
    const Prog_TorrentInfo *torrent = &state->torrent;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_TorrentProgress;
    input->name = StrCopy(&job->arena, state->previewPath);
    // What it downloads to is beside it: a folder of its name, or the one file of a single file's torrent.
    String folder = Prog_ParentPath(state->previewPath);
    input->path = Prog_TorrentResume(&job->arena, state->cacheDirectory, state->previewPath);
    input->paths = ArenaPushArray(&job->arena, torrent->fileCount, String);
    input->sizes = ArenaPushArray(&job->arena, torrent->fileCount, u64);
    input->pathCount = torrent->fileCount;
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        input->paths[i] = Prog_TorrentFilePath(&job->arena, torrent, folder, i);
        input->sizes[i] = torrent->files[i].size;
    }
    job->input = input;
    state->torrentProgressJob = job;
    state->torrentProgressAt = now;
    state->torrentRead = true;
    P_JobSubmit(job);
    if (running) Prog_WakeAt(state, now + 2000000);
}

// The transfer slot downloading the .torrent at `path`, UINT32_MAX for none.
function u32 Prog_TorrentSlot(const Prog_State *state, String path)
{
    u64 hash = MapHashBytes(path.value, path.length);
    for (u32 i = Prog_MaxTransfers; i < Prog_TransferSlots; ++i) if (state->transfers[i].job && state->transfers[i].sourceHash == hash) return i;
    return UINT32_MAX;
}

// Where the .torrent at `path` is among Torrents.conf's lines while it waits for a slot, UINT64_MAX while it downloads or is not there.
function u64 Prog_TorrentWaiting(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->torrents.header.count; ++i) {
        String line = state->torrents.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (StrIsEqual(StrFromTo(line, 0, (i64)tab.value), path)) return Prog_TorrentSlot(state, path) == UINT32_MAX ? i : UINT64_MAX;
    }
    return UINT64_MAX;
}

// Starts the torrents waiting in Torrents.conf, in its order, while there are free slots; one whose .torrent is gone is dropped.
function void Prog__StartWaitingTorrents(Prog_State *state)
{
    Scratch scratch = GetScratch();
    u64 count = state->torrents.header.count;
    String *lines = ArenaPushArray(scratch.arena, count + 1, String);
    for (u64 i = 0; i < count; ++i) lines[i] = StrCopy(scratch.arena, state->torrents.v[i]);
    for (u64 i = 0; i < count; ++i) {
        Index tab = StrIndexChar(lines[i], '\t', SSF_CountOnFail);
        String path = StrFromTo(lines[i], 0, (i64)tab.value), selection = StrFrom(lines[i], Min(tab.value + 1, lines[i].length));
        if (Prog_TorrentSlot(state, path) != UINT32_MAX) continue;
        b32 free = false;
        for (u32 s = Prog_MaxTransfers; s < Prog_TransferSlots; ++s) free |= !state->transfers[s].job;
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
    if (state->torrent.fileCount && state->torrentSkip && StrIsEqual(path, state->previewPath)) {
        b32 any = false;
        for (u32 i = 0; i < state->torrent.fileCount; ++i) any |= !state->torrentSkip[i] && !state->torrent.files[i].pad;
        if (!any) return;
        selection = Prog_TorrentSelection(&state->frameArena, &state->torrent, state->torrentSkip);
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
    if (StrIsEqual(state->previewPath, path)) state->torrentRead = false;
    // One downloaded whole goes to the bin when the settings say so, as nothing more comes from it; the bin gives it back.
    if (finished && state->deleteFinishedTorrents && Prog_TorrentWhole(path, selection)) Prog_TrashPaths(state, &path, 1, Prog_ParentPath(path));
}

function void Prog_ResumeTorrents(Prog_State *state)
{
    Prog__StartWaitingTorrents(state);
}
