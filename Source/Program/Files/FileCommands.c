// The commands on files: cut, copied, pasted, deleted and made.

// The transfer slot the job took, NULL without one.
// One that runs a program for minutes or hours, a download or a compression, needs a slot, whose card can pause and stop it, and is not started without one.
function Prog_Transfer *Prog_FileJobOp(Prog_State *state, Prog_JobKind kind, const String *paths, u64 count, String directory, b32 flag, String name, Prog_TransferOp op)
{
    if (!directory.length || (kind != Prog_JobKind_Create && kind != Prog_JobKind_Restore && !count)) return NULL;
    b32 tool = op == Prog_TransferOp_CompressVideo || op == Prog_TransferOp_ConvertAudio || op == Prog_TransferOp_ExtractCover || op == Prog_TransferOp_Download || op == Prog_TransferOp_Torrent || op == Prog_TransferOp_TorrentFetch;
    Prog_Transfer *transfer = NULL;
    // A torrent's download takes one of the torrents' own slots, and the rest the others.
    u32 first = op == Prog_TransferOp_Torrent ? Prog_MaxTransfers : 0, end = op == Prog_TransferOp_Torrent ? Prog_TransferSlots : Prog_MaxTransfers;
    for (u32 i = first; kind == Prog_JobKind_Transfer && i < end && !transfer; ++i) if (!state->transfers[i].job) transfer = &state->transfers[i];
    if (tool && !transfer) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("transfer.busy"), Tr("Too many transfers at once"), Tr("Wait for one of them to finish, or stop one."));
        return NULL;
    }
    P_Job *job = P_JobCreate(op == Prog_TransferOp_AudioTags ? &state->queues[Prog_Queue_Tags] : tool ? &state->queues[Prog_Queue_Tools] : &state->queues[Prog_Queue_Long], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = (u8)kind;
    input->transferOp = (u8)op;
    input->archiveLevel = state->archiveLevel;
    input->videoCodec = state->videoCodec;
    input->videoQuality = state->videoQuality;
    input->audioFormat = state->audioFormat;
    input->downloadAudio = state->downloadAudio;
    input->downloadPlaylist = state->downloadPlaylist;
    if (op == Prog_TransferOp_Torrent || op == Prog_TransferOp_TorrentFetch) input->cache = StrCopy(&job->arena, state->cacheDirectory);
    input->path = StrCopy(&job->arena, directory);
    input->paths = ArenaPushArray(&job->arena, Max(count, (u64)1), String);
    for (u64 i = 0; i < count; ++i) input->paths[i] = StrCopy(&job->arena, paths[i]);
    input->pathCount = count;
    input->move = kind == Prog_JobKind_Transfer && flag;
    input->folder = kind == Prog_JobKind_Create && flag;
    input->confirm = (kind == Prog_JobKind_EmptyTrash || kind == Prog_JobKind_Delete) && flag;
    input->name = StrCopy(&job->arena, name);
    input->focusedAtStart = Prog_FocusedPath(state, &job->arena);
    // A copy or move takes a free slot for its progress and questions; without one, taken names get numbers.
    if (transfer) {
        String target = P_IsServerPath(directory) ? Prog_PathName(state, directory) : Prog_EntryLeaf(directory);
        *transfer = (Prog_Transfer){ .job = job, .move = input->move, .op = (u8)op, .started = PlatformNowMicroseconds(),
                                     .targetLength = (u32)Min(target.length, sizeof(transfer->target)), .targetHash = MapHashBytes(directory.value, directory.length) };
        MemCopy(transfer->target, target.value, transfer->targetLength);
        atomic_store(&transfer->progress.policy, P_Conflict_Ask);
        input->progress = &transfer->progress;
    }
    job->input = input;
    P_JobSubmit(job);
    return transfer;
}

function void Prog_FileJob(Prog_State *state, Prog_JobKind kind, const String *paths, u64 count, String directory, b32 flag, String name)
{
    Prog_FileJobOp(state, kind, paths, count, directory, flag, name, Prog_TransferOp_None);
}

// `stem` and `extension` as a name nothing in `directory` has yet: as it is, then with " (2)", " (3)" and so on.
function String Prog_FreeName(Arena *arena, String directory, String stem, String extension)
{
    String name = StrFormat(arena, "%S%S", stem, extension);
    for (u32 n = 2; n < 1000 && P_PathExists(Prog_JoinPath(arena, directory, name)); ++n) name = StrFormat(arena, "%S (%u)%S", stem, n, extension);
    return name;
}

// `paths` as the system writes them, a line each, those a command line would split or misread in quotes.
function String Prog_QuotedPaths(Arena *arena, const String *paths, u64 count)
{
    StrBuilder text = {0};
    for (u64 i = 0; i < count; ++i) {
        String path = P_NativePath(arena, paths[i]);
        b32 quote = false;
        for (u64 k = 0; k < path.length && !quote; ++k) {
            u8 c = (u8)path.value[k];
            quote = c == ' ' || c == '\t' || c == '&' || c == '(' || c == ')' || c == '^' || c == ';' || c == ',' || c == '=' || c == '!' || c == '\'' ||
                    c == '`' || c == '$' || c == '[' || c == ']' || c == '{' || c == '}' || c == '+' || c == '~' || c == '#' || c == '%';
        }
        if (i) StrBuildChar(arena, &text, '\n');
        if (quote) StrBuildChar(arena, &text, '"');
        StrBuildStr(arena, &text, path);
        if (quote) StrBuildChar(arena, &text, '"');
    }
    return text.buffer;
}

// The folders the selection, or the focused item without one, stands for: folders themselves and files' containing folders, each once.
function ArrayStr Prog_OpenFolders(Prog_State *state, Arena *arena)
{
    ArrayStr result = {0};
    for (u64 i = 0; !state->loading && i < state->directory.count; ++i) {
        const Prog_Entry *entry = &state->directory.entries[i];
        if (!(state->selectedCount ? entry->selected : state->hasFocus && i == state->focusedRow)) continue;
        String name = entry->file.kind == P_FileKind_Directory ? entry->file.name : Prog_EntryParent(entry->file.name);
        String path = name.length ? Prog_JoinPath(arena, state->directory.path, name) : state->directory.path;
        b32 seen = false;
        for (u64 k = 0; k < result.header.count && !seen; ++k) seen = StrIsEqual(result.v[k], path);
        if (!seen) ArrayPush(arena, result, path);
    }
    return result;
}

// The folder a paste or a new item goes into: in a tree's rows the focused folder when it is unfolded, or else the one the focused item is in;
// the shown folder otherwise.
function String Prog__PasteFolder(Prog_State *state, Arena *arena)
{
    if (!state->directory.tree || !state->treeNested || !state->hasFocus || state->focusedRow >= state->directory.count) return state->directory.path;
    const Prog_Entry *entry = &state->directory.entries[state->focusedRow];
    String name = entry->file.kind == P_FileKind_Directory && Prog_TreeIsOpen(state, entry->file.name) ? entry->file.name : Prog_EntryParent(entry->file.name);
    return name.length ? Prog_JoinPath(arena, state->directory.path, name) : state->directory.path;
}

function void Prog_FileCommand(Prog_State *state, Prog_CommandKind kind)
{
    if (state->loading || state->renaming) return;
    Arena *frame = &state->frameArena;
    String *paths = NULL;
    u64 count = Prog_SelectedPaths(state, frame, &paths);
    // The keys that trash and delete act on what the disk usage chose, while it was pressed last.
    String folder = state->directory.path;
    String chosen = kind == Prog_CommandKind_Trash || kind == Prog_CommandKind_SelectionDelete ? Prog_UsageChosen(state, frame, state->usageMenu) : (String){0};
    if (chosen.length) {
        paths[0] = chosen;
        count = 1;
        folder = Prog_ParentPath(chosen);
    }
    switch (kind) {
        case Prog_CommandKind_CopySelection:
        case Prog_CommandKind_CutSelection: {
            if (!count) break;
            PlatformClipboardSetFiles(paths, count, kind == Prog_CommandKind_CutSelection);
            ArenaClear(&state->cutArena);
            state->cutPaths = (typeof(state->cutPaths)){0};
            if (kind == Prog_CommandKind_CutSelection) {
                for (u64 i = 0; i < count; ++i) MapsPut(&state->cutArena, state->cutPaths, StrCopy(&state->cutArena, paths[i]), true);
                state->cutSequence = PlatformClipboardSequence();
            }
        } break;
        case Prog_CommandKind_Paste: {
            ArrayStr files = {0};
            b32 cut = false;
            // A web address pasted without files is downloaded into the folder.
            String url = Prog_TrimSpaces(PlatformClipboardGetText(frame)), into = Prog__PasteFolder(state, frame);
            if (PlatformClipboardGetFiles(frame, &files, &cut)) Prog_FileJob(state, Prog_JobKind_Transfer, files.v, files.header.count, into, cut, (String){0});
            else if (Prog_IsTorrent(url) && (Prog_IsWebUrl(url) || Prog_IsMagnet(url)) && !Prog_Distant(state) && !P_IsTrashFolder(state->directory.path) &&
                     !StrIsEqual(state->directory.path, Prog_ThisPC)) {
                // A magnet link or a .torrent's web address, whose .torrent Aria2 Next fetches for its files to be chosen in the inspector.
                Prog_FileJobOp(state, Prog_JobKind_Transfer, &url, 1, into, false, (String){0}, Prog_TransferOp_TorrentFetch);
            } else if (Prog_IsWebUrl(url) && !Prog_Distant(state) && !P_IsTrashFolder(state->directory.path) && !StrIsEqual(state->directory.path, Prog_ThisPC)) {
                Prog_FileJobOp(state, Prog_JobKind_Transfer, &url, 1, into, false, (String){0}, Prog_TransferOp_Download);
            }
            // Cut files pasted are no longer dimmed where they were.
            if (cut) {
                ArenaClear(&state->cutArena);
                state->cutPaths = (typeof(state->cutPaths)){0};
            }
        } break;
        case Prog_CommandKind_PasteLink: {
            ArrayStr files = {0};
            b32 cut = false;
            if (PlatformClipboardGetFiles(frame, &files, &cut)) Prog_FileJob(state, Prog_JobKind_Link, files.v, files.header.count, Prog__PasteFolder(state, frame), false, (String){0});
        } break;
        case Prog_CommandKind_Trash:
            // In the bin, as in Explorer's, the key that trashes deletes for good, after asking.
            // So does the one on a server, which has no bin.
            if (!P_IsTrashFolder(folder) && !P_IsServerPath(folder)) {
                Prog_FileJob(state, Prog_JobKind_Trash, paths, count, folder, false, (String){0});
                break;
            }
            [[fallthrough]];
        case Prog_CommandKind_SelectionDelete: {
            // Where the system asks itself, the delete starts at once and its own confirmation comes first; elsewhere nothing is deleted
            // until the confirmation here is accepted.
            if (!count) break;
            if (P_DeleteAsks(folder)) {
                Prog_FileJob(state, Prog_JobKind_Delete, paths, count, folder, true, (String){0});
                break;
            }
            ArenaClear(&state->confirmArena);
            state->confirmPaths = ArenaPushArray(&state->confirmArena, count, String);
            for (u64 i = 0; i < count; ++i) state->confirmPaths[i] = StrCopy(&state->confirmArena, paths[i]);
            state->confirmCount = count;
            state->confirmingDelete = true;
            state->filtering = false;
        } break;
        case Prog_CommandKind_Duplicate: {
            // Each copy goes next to its original, so an expanded listing duplicates the items of one folder at a time.
            u64 *rows = ArenaPushArray(frame, Max(count, (u64)1), u64);
            u64 rowCount = 0;
            for (u64 i = 0; i < state->directory.count && rowCount < count; ++i) {
                if (state->selectedCount ? state->directory.entries[i].selected : i == state->focusedRow) rows[rowCount++] = i;
            }
            String *names = ArenaPushArray(frame, Max(count, (u64)1), String);
            String folder = Prog_RowsFolder(state, frame, rows, &rowCount, names);
            for (u64 i = 0; i < rowCount; ++i) paths[i] = Prog_JoinPath(frame, folder, names[i]);
            Prog_FileJob(state, Prog_JobKind_Transfer, paths, rowCount, folder, false, (String){0});
        } break;
        case Prog_CommandKind_CompressZip:
        case Prog_CommandKind_Compress7z: {
            // Named after the one item packed, or after the folder they are in, beside them.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->directory.path)) break;
            String folder = Prog_ParentPath(paths[0]);
            String stem = count == 1 ? (P_IsDirectory(paths[0]) ? Prog_EntryLeaf(paths[0]) : Prog_NameStem(Prog_EntryLeaf(paths[0]))) : Prog_EntryLeaf(folder);
            String name = Prog_FreeName(frame, folder, stem.length ? stem : NoTr("Archive"), kind == Prog_CommandKind_CompressZip ? S(".zip") : S(".7z"));
            Prog_FileJobOp(state, Prog_JobKind_Transfer, paths, count, folder, false, name, Prog_TransferOp_Pack);
        } break;
        case Prog_CommandKind_ExtractHere:
        case Prog_CommandKind_ExtractToFolder: {
            if (count != 1 || Prog_Distant(state) || !Prog_IsArchiveName(paths[0])) break;
            String folder = Prog_ParentPath(paths[0]);
            b32 here = kind == Prog_CommandKind_ExtractHere;
            String name = here ? (String){0} : Prog_FreeName(frame, folder, Prog_NameStem(Prog_EntryLeaf(paths[0])), (String){0});
            Prog_FileJobOp(state, Prog_JobKind_Transfer, paths, 1, folder, false, name, here ? Prog_TransferOp_ExtractHere : Prog_TransferOp_ExtractToFolder);
        } break;
        case Prog_CommandKind_CompressVideo: {
            // The videos among the items, each compressed beside itself.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->directory.path)) break;
            u64 videos = 0;
            for (u64 i = 0; i < count; ++i) if (Prog_IsVideo(paths[i])) paths[videos++] = paths[i];
            if (videos) Prog_FileJobOp(state, Prog_JobKind_Transfer, paths, videos, Prog_ParentPath(paths[0]), false, (String){0}, Prog_TransferOp_CompressVideo);
        } break;
        case Prog_CommandKind_ConvertAudio: {
            // The audio files among the items, and those of the folders among them, which the job tells apart off this thread, each into the
            // format's folder beside it, or the one named for it; the job picks the format from the files it finds.
            // The card shows the folder the inspector's row shows for them.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->directory.path)) break;
            String named = StrMake((const char *)state->audioFolder, state->audioFolderLength);
            u32 format = state->bulk.count ? Prog_InspectorConvertFormat(state) : Prog_ConvertFormat(state->audioFormat, paths, count);
            String folder = Prog_AudioFolder(format, named);
            Prog_Transfer *transfer = Prog_FileJobOp(state, Prog_JobKind_Transfer, paths, count, Prog_ParentPath(paths[0]), false, named, Prog_TransferOp_ConvertAudio);
            if (transfer) {
                transfer->targetLength = (u32)Min(folder.length, sizeof(transfer->target));
                MemCopy(transfer->target, folder.value, transfer->targetLength);
            }
        } break;
        case Prog_CommandKind_DownloadTorrent: {
            // With Aria2 Next, whatever program the system opens torrents with.
            if (Prog_Distant(state) || P_IsTrashFolder(state->directory.path)) break;
            for (u64 i = 0; i < count; ++i) if (Prog_IsTorrent(paths[i])) Prog_DownloadTorrentFile(state, paths[i]);
        } break;
        case Prog_CommandKind_CopyAsPath: {
            // Without a selection, the shown folder's path.
            if (!state->selectedCount) {
                if (state->directory.path.length && !StrIsEqual(state->directory.path, Prog_ThisPC)) {
                    PlatformClipboardSetText(P_NativePath(frame, state->directory.path));
                    state->pathFlashTime = PlatformNowMicroseconds();
                }
                break;
            }
            StrBuilder text = {0};
            for (u64 i = 0; i < count; ++i) {
                if (i) StrBuildChar(frame, &text, '\n');
                StrBuildStr(frame, &text, P_NativePath(frame, paths[i]));
            }
            if (count) {
                PlatformClipboardSetText(text.buffer);
                state->itemsFlashTime = PlatformNowMicroseconds();
            }
        } break;
        case Prog_CommandKind_CopyAsPathSmart: {
            String *shown = paths;
            u64 shownCount = count;
            if (!state->selectedCount) {
                if (!state->directory.path.length || StrIsEqual(state->directory.path, Prog_ThisPC)) break;
                shown = &state->directory.path;
                shownCount = 1;
            }
            PlatformClipboardSetText(Prog_QuotedPaths(frame, shown, shownCount));
            if (state->selectedCount) state->itemsFlashTime = PlatformNowMicroseconds();
            else state->pathFlashTime = PlatformNowMicroseconds();
        } break;
        case Prog_CommandKind_CreateFolder:
        case Prog_CommandKind_CreateFile: {
            b32 folder = kind == Prog_CommandKind_CreateFolder;
            Prog_FileJob(state, Prog_JobKind_Create, NULL, 0, Prog__PasteFolder(state, frame), folder, folder ? Tr("New folder") : Tr("New file"));
        } break;
        default: InvalidPath;
    }
}

// Whether files dropped on `entry` start it with them, as a program or a script does in Explorer, whose own drop targets do it; elsewhere a drop
// on a file goes to its folder.
function b32 Prog_RunsDropped(const Prog_Entry *entry)
{
#if defined(_WIN32)
    local_persist const String kinds[] = { SInit(".exe"), SInit(".bat"), SInit(".cmd"), SInit(".com") };
    String name = entry->file.name;
    for (u32 i = 0; entry->file.kind == P_FileKind_File && i < CArrayCount(kinds); ++i) {
        if (name.length > kinds[i].length && Prog_EqualFolded(StrFrom(name, name.length - kinds[i].length), kinds[i])) return true;
    }
#endif
    (void)entry;
    return false;
}
