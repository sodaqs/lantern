// The slots of the work on files that shows its progress.

// Copies or moves as P_TransferItems does, and copies into and out of archives: out of one by taking the items out, into one by adding
// them, where items of another archive go by way of this run's folder. A move into or out of an archive copies, so that the archive and the
// files it was made from both stay whole.
// Carries out a Transfer's archive operation, with where its result was placed: the new archive, the new folder, or what came out.
function P_FileError Prog__TransferOp(Arena *arena, const Prog_JobInput *input, ArrayStr *placed, const P_CancelToken *cancel)
{
    P_FileError result = {0};
    if (input->transferOp == Prog_TransferOp_CompressVideo) {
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
    if (input->transferOp == Prog_TransferOp_Torrent) {
        result = Prog_DownloadTorrent(arena, input->cache, input->paths[0], input->path, input->name, input->progress, cancel, placed);
        // Stopped from its card it leaves nothing behind; a quit keeps what is down, for the next run to go on from.
        if (P_IsCancelled(cancel) && input->progress && atomic_load(&input->progress->discard)) Prog_DiscardTorrent(arena, input->cache, input->paths[0], input->path);
        return result;
    }
    if (input->transferOp == Prog_TransferOp_ConvertAudio) {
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
    if (input->transferOp == Prog_TransferOp_AudioTags) {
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
    if (input->transferOp == Prog_TransferOp_ExtractCover) {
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
    if (input->transferOp == Prog_TransferOp_TorrentFetch) return Prog_FetchTorrent(arena, input->cache, input->paths[0], input->path, input->progress, cancel, placed);
    if (input->transferOp == Prog_TransferOp_Download) return Prog_DownloadUrl(arena, input->paths[0], input->path, input->downloadAudio, input->downloadPlaylist, input->progress, cancel, placed);
    if (input->transferOp == Prog_TransferOp_Pack) {
        String archive = Prog_JoinPath(arena, input->path, input->name);
        result = P_AddToArchive(arena, archive, (String){0}, input->paths, input->pathCount, input->archiveLevel, input->progress, cancel);
        if (!result.code) ArrayPush(arena, *placed, archive);
        return result;
    }
    if (!input->pathCount) return (P_FileError){ .code = 1, .message = TrMark("No archive to take out") };
    String archive = input->paths[0], into = input->path;
    if (input->transferOp == Prog_TransferOp_ExtractToFolder) {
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
    if (input->transferOp == Prog_TransferOp_ExtractToFolder) ArrayPush(arena, *placed, into);
    else for (u64 i = 0; i < top.files.header.count; ++i) ArrayPush(arena, *placed, Prog_JoinPath(arena, into, names[i]));
    return result;
}

function P_FileError Prog_RunTransfer(Arena *arena, const Prog_JobInput *input, ArrayStr *placed, const P_CancelToken *cancel)
{
    if (input->transferOp) return Prog__TransferOp(arena, input, placed, cancel);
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
