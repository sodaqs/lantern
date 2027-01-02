// Work on files that shows how far it is on a card: copies and moves, archives packed and taken out, videos and audio made into others, downloads.

// Carries out a Transfer's archive operation, with where its result was placed: the new archive, the new folder, or what came out.
function P_FileError Prog__TransferOp(Arena *arena, const Prog_TransferInput *input, ArrayStr *placed, const P_CancelToken *cancel)
{
    P_FileError result = {0};
    if (input->op == Prog_TransferOp_CompressVideo) {
        // Counted in milliseconds of video, all of them first.
        u64 *lengths = ArenaPushArray(arena, Max(input->pathCount, (u64)1), u64), total = 0, done = 0;
        for (u64 i = 0; i < input->pathCount && !P_IsCancelled(cancel); ++i) total += lengths[i] = Prog_MediaLength(arena, input->paths[i], cancel);
        if (input->progress) {
            atomic_store(&input->progress->totalBytes, Max(total, (u64)1));
            atomic_store(&input->progress->totalItems, input->pathCount);
        }
        for (u64 i = 0; i < input->pathCount && !result.code && !P_IsCancelled(cancel); ++i) {
            String output = {0};
            result = Prog_CompressVideo(arena, input->paths[i], input->videoCodec, input->videoQuality, done, input->progress, cancel, &output);
            if (!result.code) ArrayPush(arena, *placed, output);
            done += lengths[i];
            if (input->progress) atomic_store(&input->progress->doneItems, i + 1);
        }
        return result;
    }
    if (input->op == Prog_TransferOp_Torrent) {
        result = Prog_DownloadTorrent(arena, input->cache, input->paths[0], input->path, input->name, input->progress, cancel, placed);
        // Stopped from its card it leaves nothing behind; a quit keeps what is down, for the next run to go on from.
        if (P_IsCancelled(cancel) && input->progress && atomic_load(&input->progress->discard)) Prog_DiscardTorrent(arena, input->cache, input->paths[0], input->path);
        return result;
    }
    if (input->op == Prog_TransferOp_ConvertAudio) {
        // A folder's audio files go as the files do, all of them, and anything else stays; each is counted in milliseconds of audio, all of
        // them first.
        ArrayStr files = {0};
        for (u64 i = 0; i < input->pathCount && !P_IsCancelled(cancel); ++i) {
            if (Prog_IsAudio(input->paths[i])) {
                ArrayPush(arena, files, input->paths[i]);
                continue;
            }
            if (!P_IsDirectory(input->paths[i])) continue;
            P_DirectoryResult listed = P_EnumerateDirectory(arena, input->paths[i], cancel);
            for (u64 f = 0; f < listed.files.header.count; ++f) {
                const P_File *file = &listed.files.v[f];
                if (file->kind != P_FileKind_Directory && !file->hidden && Prog_IsAudio(file->name)) ArrayPush(arena, files, Prog_JoinPath(arena, input->paths[i], file->name));
            }
        }
        if (!files.header.count && !P_IsCancelled(cancel)) return (P_FileError){ .code = 1, .message = TrMark("There is no audio file to convert") };
        // Not into the format they are all in, and into its folder unless one was named.
        u32 format = Prog_ConvertFormat(input->audioFormat, files.v, files.header.count);
        String folder = Prog_AudioFolder(format, input->name);
        u64 *lengths = ArenaPushArray(arena, Max(files.header.count, (u64)1), u64), total = 0, done = 0;
        for (u64 i = 0; i < files.header.count && !P_IsCancelled(cancel); ++i) total += lengths[i] = Prog_MediaLength(arena, files.v[i], cancel);
        if (input->progress) {
            atomic_store(&input->progress->totalBytes, Max(total, (u64)1));
            atomic_store(&input->progress->totalItems, files.header.count);
        }
        for (u64 i = 0; i < files.header.count && !result.code && !P_IsCancelled(cancel); ++i) {
            String output = {0};
            result = Prog_ConvertAudio(arena, files.v[i], format, folder, done, input->progress, cancel, &output);
            done += lengths[i];
            if (input->progress) atomic_store(&input->progress->doneItems, i + 1);
        }
        return result;
    }
    if (input->op == Prog_TransferOp_AudioTags) {
        // Each file in turn, as many as were given, but for the cover's picture after them.
        P_FileError written = {0};
        u64 files = input->name.length ? input->pathCount : input->pathCount - 1;
        String cover = input->name.length ? (String){0} : input->paths[input->pathCount - 1];
        if (input->progress) atomic_store(&input->progress->totalItems, files);
        for (u64 i = 0; i < files && !P_IsCancelled(cancel); ++i) {
            // A file that takes no cover keeps its own when the others get one.
            if (cover.length && !Prog_AudioHoldsCover(input->paths[i])) continue;
            P_FileError one = Prog_WriteAudioTags(arena, input->paths[i], input->name, cover, cancel);
            if (one.code && !written.code) written = one;
            if (input->progress) atomic_store(&input->progress->doneItems, i + 1);
        }
        return written;
    }
    if (input->op == Prog_TransferOp_ExtractCover) {
        // One file's cover, or of several files a picture for each cover that differs: one the same as a cover already saved is removed again.
        u64 *seen = ArenaPushArray(arena, Max(input->pathCount, (u64)1), u64), seenCount = 0;
        for (u64 i = 0; i < input->pathCount && !P_IsCancelled(cancel); ++i) {
            String cover = {0};
            P_FileError one = Prog_ExtractCover(arena, input->paths[i], cancel, &cover);
            if (one.code) {
                if (input->pathCount == 1) result = one;
                continue;
            }
            Scratch scratch = GetScratchEx(arena);
            String bytes = {0};
            u64 hash = P_ReadFile(scratch.arena, cover, &bytes) ? MapHashBytes(bytes.value, bytes.length) : i + 1;
            b32 repeat = Prog_NoteHash(seen, &seenCount, hash);
            if (repeat) P_DeleteItems(scratch.arena, &cover, 1, false, NULL);
            ReleaseScratch(scratch);
            if (!repeat) ArrayPush(arena, *placed, cover);
        }
        if (input->pathCount > 1 && !seenCount) result = (P_FileError){ .code = 1, .message = TrMark("The files have no cover") };
        return result;
    }
    if (input->op == Prog_TransferOp_TorrentFetch) return Prog_FetchTorrent(arena, input->cache, input->paths[0], input->path, input->progress, cancel, placed);
    if (input->op == Prog_TransferOp_Download) return Prog_DownloadUrl(arena, input->paths[0], input->path, input->downloadAudio, input->downloadPlaylist, input->progress, cancel, placed);
    if (input->op == Prog_TransferOp_Pack) {
        String archive = Prog_JoinPath(arena, input->path, input->name);
        result = P_AddToArchive(arena, archive, (String){0}, input->paths, input->pathCount, input->archiveLevel, input->progress, cancel);
        if (!result.code) ArrayPush(arena, *placed, archive);
        return result;
    }
    if (!input->pathCount) return (P_FileError){ .code = 1, .message = TrMark("No archive to take out") };
    String archive = input->paths[0], into = input->path;
    if (input->op == Prog_TransferOp_ExtractToFolder) {
        String made = {0};
        result = P_CreateItem(arena, input->path, input->name, true, &made);
        if (result.code) return result;
        into = Prog_JoinPath(arena, input->path, made);
    }
    // Everything at the archive's top, which brings the rest along.
    P_DirectoryResult top = P_EnumerateArchive(arena, archive, (String){0}, cancel);
    if (top.errorCode) return (P_FileError){ .code = top.errorCode, .message = top.errorString };
    String *names = ArenaPushArray(arena, Max(top.files.header.count, (u64)1), String);
    for (u64 i = 0; i < top.files.header.count; ++i) names[i] = top.files.v[i].name;
    result = P_ExtractArchive(arena, archive, (String){0}, names, top.files.header.count, into, input->progress, cancel);
    if (result.code) return result;
    if (input->op == Prog_TransferOp_ExtractToFolder) ArrayPush(arena, *placed, into);
    else for (u64 i = 0; i < top.files.header.count; ++i) ArrayPush(arena, *placed, Prog_JoinPath(arena, into, names[i]));
    return result;
}

// Copies or moves as P_TransferItems does, and copies into and out of archives: out of one by taking the items out, into one by adding
// them, where items of another archive go by way of this run's folder. A move into or out of an archive copies, so that the archive and the
// files it was made from both stay whole.
function P_FileError Prog_RunTransfer(Arena *arena, const Prog_TransferInput *input, ArrayStr *placed, const P_CancelToken *cancel)
{
    if (input->op) return Prog__TransferOp(arena, input, placed, cancel);
    String toArchive = {0}, toInner = {0}, fromArchive = {0}, fromInner = {0};
    b32 into = Prog_InArchive(input->path, &toArchive, &toInner);
    // Only the copy of an archive inside another could take them, which goes at the end of the run.
    if (into && Prog_ArchiveNested(input->path)) return (P_FileError){ .code = 1, .message = TrMark("Items cannot be added to an archive inside another") };
    b32 outOf = input->pathCount && Prog_ResolveArchive(arena, Prog_ParentPath(input->paths[0]), &fromArchive, &fromInner, cancel);
    if (!into && !outOf) return P_TransferItems(arena, input->paths, input->pathCount, input->path, input->move, input->progress, placed, cancel);
    Scratch scratch = GetScratchEx(arena);
    String *names = ArenaPushArray(scratch.arena, Max(input->pathCount, (u64)1), String);
    for (u64 i = 0; i < input->pathCount; ++i) names[i] = Prog_EntryLeaf(input->paths[i]);
    P_FileError result = {0};
    if (!into) {
        result = P_ExtractArchive(arena, fromArchive, fromInner, names, input->pathCount, input->path, input->progress, cancel);
        // Taken out under their own names, which are selected as a copy's are.
        for (u64 i = 0; !result.code && placed && i < input->pathCount; ++i) ArrayPush(arena, *placed, Prog_JoinPath(arena, input->path, names[i]));
    } else {
        const String *sources = input->paths;
        if (outOf) {
            String run = P_RunFolder(scratch.arena), made = {0};
            result = run.length ? P_CreateItem(scratch.arena, run, S("transfer"), true, &made) : (P_FileError){ .code = 1, .message = TrMark("No temporary folder to take the items out into") };
            String through = Prog_JoinPath(scratch.arena, run, made);
            if (!result.code) result = P_ExtractArchive(arena, fromArchive, fromInner, names, input->pathCount, through, input->progress, cancel);
            String *taken = ArenaPushArray(scratch.arena, Max(input->pathCount, (u64)1), String);
            for (u64 i = 0; i < input->pathCount; ++i) taken[i] = Prog_JoinPath(scratch.arena, through, names[i]);
            sources = taken;
        }
        if (!result.code) result = P_AddToArchive(arena, toArchive, toInner, sources, input->pathCount, input->archiveLevel, input->progress, cancel);
    }
    ReleaseScratch(scratch);
    return result;
}

function void Prog__TransferRun(P_Job *job)
{
    const Prog_TransferInput *input = job->input;
    Prog_Transferred *result = job->result = ArenaPushStruct(&job->arena, Prog_Transferred);
    result->error = Prog_RunTransfer(&job->arena, input, &result->placed, &job->cancelToken);
    // Compressed videos are measured for the notice of how much smaller they came out.
    for (u64 i = 0; input->op == Prog_TransferOp_CompressVideo && i < result->placed.header.count && i < input->pathCount; ++i) {
        u64 before = 0, after = 0;
        if (P_FileSize(input->paths[i], &before) && P_FileSize(result->placed.v[i], &after)) {
            result->sizeBefore += before;
            result->sizeAfter += after;
        }
    }
}

// Takes the card of a job that is done away.
function void Prog_FreeTransfer(Prog_State *state, const P_Job *job)
{
    for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->files.transfers[i].job == job) state->files.transfers[i].job = NULL;
}

// Shows a card of how far `job` is that fetches the file `name` to open it, out of an archive or with `server` from a server, and returns what it
// tells that in; NULL without a free slot for one.
function P_Progress *Prog_ShowOpening(Prog_State *state, P_Job *job, String name, b32 server)
{
    for (u32 i = 0; i < Prog_MaxTransfers; ++i) {
        Prog_Transfer *transfer = &state->files.transfers[i];
        if (transfer->job) continue;
        *transfer = (Prog_Transfer){ .job = job, .opening = true, .server = server, .started = PlatformNowMicroseconds(), .targetLength = (u32)Min(name.length, sizeof(transfer->target)) };
        MemCopy(transfer->target, name.value, transfer->targetLength);
        return &transfer->progress;
    }
    return NULL;
}

function void Prog__TransferGone(Prog_State *state, P_Job *job)
{
    const Prog_TransferInput *input = job->input;
    Prog_FreeTransfer(state, job);
    if (input->op == Prog_TransferOp_Torrent) Prog_TorrentOver(state, input->paths[0]);
}

// The notice of each operation that failed, by its kind and its title; a move has its own.
typedef struct Prog__TransferNotice {
    String key;
    String title;
} Prog__TransferNotice;

global const Prog__TransferNotice Prog__TransferNotices[Prog_TransferOp_Count] = {
    [Prog_TransferOp_None] = { SInit("copy.failed"), TrInit("Copy failed") },
    [Prog_TransferOp_Pack] = { SInit("compress.failed"), TrInit("Compress failed") },
    [Prog_TransferOp_ExtractHere] = { SInit("extract.failed"), TrInit("Extract failed") },
    [Prog_TransferOp_ExtractToFolder] = { SInit("extract.failed"), TrInit("Extract failed") },
    [Prog_TransferOp_CompressVideo] = { SInit("compressvideo.failed"), TrInit("Compress video failed") },
    [Prog_TransferOp_Download] = { SInit("download.failed"), TrInit("Download failed") },
    [Prog_TransferOp_Torrent] = { SInit("download.failed"), TrInit("Download failed") },
    [Prog_TransferOp_TorrentFetch] = { SInit("download.failed"), TrInit("Download failed") },
    [Prog_TransferOp_AudioTags] = { SInit("savetags.failed"), TrInit("Saving the tags failed") },
    [Prog_TransferOp_ExtractCover] = { SInit("savecover.failed"), TrInit("Saving the cover failed") },
    [Prog_TransferOp_ConvertAudio] = { SInit("convertaudio.failed"), TrInit("Converting the audio failed") },
};
global const Prog__TransferNotice Prog__MoveNotice = { SInit("move.failed"), TrInit("Move failed") };

// Selects what a transfer placed where its folder is shown, once the listing shows it.
function void Prog__ShowPlaced(Prog_State *state, const Prog_TransferInput *input, ArrayStr placed)
{
    Arena *frame = &state->frameArena;
    // A new archive is selected and renamed, as a new folder is, its name before .zip ready to be typed over.
    String packed = input->op == Prog_TransferOp_Pack && placed.header.count == 1 ? Prog_EntryLeaf(placed.v[0]) : (String){0};
    if (packed.length) packed = Prog_ListedName(frame, state, input->path, packed);
    if (packed.length && Prog_RenameNext(state, packed)) return;
    // The first item placed, past any merged into one already there, which has no place of its own.
    u64 shown = 0;
    while (shown < placed.header.count && !placed.v[shown].length) ++shown;
    if (shown == placed.header.count || !Prog_ListedName(frame, state, input->path, Prog_FolderName(placed.v[shown])).length) return;
    // Not while the user has gone on to another item since it started, which they keep.
    if (Prog_WentOn(state, frame, input->focusedAtStart)) return;
    // What was pasted into the folder shown is selected, all of it; a torrent fetched for its files to be chosen shows them in the inspector.
    if (input->op == Prog_TransferOp_TorrentFetch) Prog_ShowInspector(&state->preview, true);
    Prog_PickNone(state);
    for (u64 i = 0; i < placed.header.count; ++i) {
        if (!placed.v[i].length) continue;
        Prog_PickNext(state, Prog_ListedName(frame, state, input->path, Prog_FolderName(placed.v[i])));
    }
}

function b32 Prog__TransferDone(Prog_State *state, P_Job *job)
{
    const Prog_TransferInput *input = job->input;
    const Prog_Transferred *result = job->result;
    P_FileError error = Prog__WorkError(job);
    Prog__TransferGone(state, job);
    Prog__FolderChanged(state, input->path);
    if (input->move) Prog__FoldersLeft(state, input->path, input->paths, input->pathCount);
    const Prog__TransferNotice *notice = input->move ? &Prog__MoveNotice : &Prog__TransferNotices[input->op];
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Error, notice->key, Prog_Tr(notice->title));
    if (!error.code && result && result->sizeBefore) {
        u32 percent = (u32)((result->sizeAfter * 100 + result->sizeBefore / 2) / result->sizeBefore);
        Prog_Notify(state, Prog_NoticeKind_Done, S("video.compressed"), Tr("Compressed"),
                    StrFormat(&state->frameArena, TrF("%S became %S, %u%% of the size."), Prog_FormatSize(&state->frameArena, result->sizeBefore),
                              Prog_FormatSize(&state->frameArena, result->sizeAfter), percent));
    }
    if (input->op == Prog_TransferOp_AudioTags) Prog_TagsSaved(state, input->paths, input->pathCount, input->name, error.code != 0);
    if (input->op == Prog_TransferOp_Torrent) Prog_TorrentDone(state, input->paths[0], input->name, !error.code && !P_IsCancelled(&job->cancelToken));
    if (!error.code && result) {
        Prog__ShowPlaced(state, input, result->placed);
        // Copies and moves that went through can be undone.
        if (result->placed.header.count == input->pathCount) {
            Prog_PushUndo(state, input->move ? Prog_UndoKind_Move : Prog_UndoKind_Copy, input->move ? input->paths : NULL, result->placed.v, input->pathCount);
            if (input->move) Prog_FollowMoved(state, input->paths, result->placed.v, input->pathCount);
        }
    }
    Prog__WorkSettled(state, error);
    return true;
}

// The same work on three queues.
global const Prog_JobType Prog_TransferJob = { .name = "Transfer", .queue = Prog_Queue_Long, .run = Prog__TransferRun, .done = Prog__TransferDone, .gone = Prog__TransferGone };
global const Prog_JobType Prog_ToolTransferJob = { .name = "ToolTransfer", .queue = Prog_Queue_Tools, .run = Prog__TransferRun, .done = Prog__TransferDone, .gone = Prog__TransferGone };
global const Prog_JobType Prog_TagTransferJob = { .name = "TagTransfer", .queue = Prog_Queue_Tags, .run = Prog__TransferRun, .done = Prog__TransferDone, .gone = Prog__TransferGone };

// The transfer slot the job took, NULL without one.
// One that runs a program for minutes or hours, a download or a compression, needs a slot, whose card can pause and stop it, and is not started without one.
function Prog_Transfer *Prog__Transfer(Prog_State *state, Prog_TransferOp op, const String *paths, u64 count, String directory, b32 move, String name)
{
    if (!directory.length || !count) return NULL;
    b32 tool = op == Prog_TransferOp_CompressVideo || op == Prog_TransferOp_ConvertAudio || op == Prog_TransferOp_ExtractCover || op == Prog_TransferOp_Download || op == Prog_TransferOp_Torrent || op == Prog_TransferOp_TorrentFetch;
    Prog_Transfer *transfer = NULL;
    // A torrent's download takes one of the torrents' own slots, and the rest the others.
    u32 first = op == Prog_TransferOp_Torrent ? Prog_MaxTransfers : 0, end = op == Prog_TransferOp_Torrent ? Prog_TransferSlots : Prog_MaxTransfers;
    for (u32 i = first; i < end && !transfer; ++i) if (!state->files.transfers[i].job) transfer = &state->files.transfers[i];
    if (tool && !transfer) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("transfer.busy"), Tr("Too many transfers at once"), Tr("Wait for one of them to finish, or stop one."));
        return NULL;
    }
    P_Job *job = Prog_JobCreate(state, op == Prog_TransferOp_AudioTags ? &Prog_TagTransferJob : tool ? &Prog_ToolTransferJob : &Prog_TransferJob, Prog_PanelId(state));
    Prog_TransferInput *input = job->input = ArenaPushStruct(&job->arena, Prog_TransferInput);
    input->op = (u8)op;
    input->archiveLevel = state->options.archiveLevel;
    input->videoCodec = state->options.videoCodec;
    input->videoQuality = state->options.videoQuality;
    input->audioFormat = state->options.audioFormat;
    input->downloadAudio = state->options.downloadAudio;
    input->downloadPlaylist = state->options.downloadPlaylist;
    if (op == Prog_TransferOp_Torrent || op == Prog_TransferOp_TorrentFetch) input->cache = StrCopy(&job->arena, state->cacheDirectory);
    input->path = StrCopy(&job->arena, directory);
    input->paths = ArenaPushArray(&job->arena, count, String);
    for (u64 i = 0; i < count; ++i) input->paths[i] = StrCopy(&job->arena, paths[i]);
    input->pathCount = count;
    input->move = move;
    input->name = StrCopy(&job->arena, name);
    input->focusedAtStart = Prog_FocusedPath(state, &job->arena);
    // A copy or move takes a free slot for its progress and questions; without one, taken names get numbers.
    if (transfer) {
        String target = P_IsServerPath(directory) ? Prog_PathName(state, directory) : Prog_EntryLeaf(directory);
        *transfer = (Prog_Transfer){ .job = job, .move = move, .op = (u8)op, .started = PlatformNowMicroseconds(),
                                     .targetLength = (u32)Min(target.length, sizeof(transfer->target)), .targetHash = MapHashBytes(directory.value, directory.length) };
        MemCopy(transfer->target, target.value, transfer->targetLength);
        atomic_store(&transfer->progress.policy, P_Conflict_Ask);
        input->progress = &transfer->progress;
    }
    P_JobSubmit(job);
    return transfer;
}

// Copies or moves `paths` into `directory`.
function void Prog_TransferPaths(Prog_State *state, const String *paths, u64 count, String directory, b32 move)
{
    Prog__Transfer(state, Prog_TransferOp_None, paths, count, directory, move, (String){0});
}

// Starts `op` on `paths`, with what it makes going into `directory`; `name` is what Prog_TransferOp says of it. The slot it took, NULL without one.
function Prog_Transfer *Prog_StartTransfer(Prog_State *state, Prog_TransferOp op, const String *paths, u64 count, String directory, String name)
{
    return Prog__Transfer(state, op, paths, count, directory, false, name);
}

// After the commands: the files cut, and the frames that the work under way asks for. True when what is shown changed.
function b32 Prog_FilesSettle(Prog_State *state)
{
    b32 result = false;
    // Cut files stay dimmed only while the clipboard still holds them.
    if (state->files.cutPaths.header.count && PlatformClipboardSequence() != state->files.cutSequence) {
        ArenaClear(&state->files.cutArena);
        state->files.cutPaths = (typeof(state->files.cutPaths)){0};
        result = true;
    }
    // Transfers and the measuring of folders redraw while they run, for their progress and questions, as often as a number can be read.
    b32 running = Prog_AnyMeasuring(state);
    for (u32 i = 0; i < Prog_TransferSlots; ++i) running |= state->files.transfers[i].job != NULL;
    if (running) Prog_WakeAt(state, PlatformNowMicroseconds() + Prog_Microseconds(Prog_Wait_ProgressFrame));
    return result;
}
