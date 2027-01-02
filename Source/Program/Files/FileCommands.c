// The commands on files: cut, copied, pasted, deleted and made.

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
    for (u64 i = 0; !state->panel.loading && i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        if (!(state->tab.selectedCount ? entry->selected : state->tab.hasFocus && i == state->tab.focusedRow)) continue;
        String name = entry->file.kind == P_FileKind_Directory ? entry->file.name : Prog_EntryParent(entry->file.name);
        String path = name.length ? Prog_JoinPath(arena, state->tab.directory.path, name) : state->tab.directory.path;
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
    if (!state->tab.directory.tree || !state->tab.treeNested || !state->tab.hasFocus || state->tab.focusedRow >= state->tab.directory.count) return state->tab.directory.path;
    const Prog_Entry *entry = &state->tab.directory.entries[state->tab.focusedRow];
    String name = entry->file.kind == P_FileKind_Directory && Prog_TreeIsOpen(state, entry->file.name) ? entry->file.name : Prog_EntryParent(entry->file.name);
    return name.length ? Prog_JoinPath(arena, state->tab.directory.path, name) : state->tab.directory.path;
}

function void Prog_FileCommand(Prog_State *state, Prog_CommandKind kind)
{
    if (state->panel.loading || state->files.renaming) return;
    Arena *frame = &state->frameArena;
    String *paths = NULL;
    u64 count = Prog_SelectedPaths(state, frame, &paths);
    // The keys that trash and delete act on what the disk usage chose, while it was pressed last.
    String folder = state->tab.directory.path;
    String chosen = kind == Prog_CommandKind_Trash || kind == Prog_CommandKind_SelectionDelete ? Prog_UsageChosen(state, frame, state->usage.menu) : (String){0};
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
            ArenaClear(&state->files.cutArena);
            state->files.cutPaths = (typeof(state->files.cutPaths)){0};
            if (kind == Prog_CommandKind_CutSelection) {
                for (u64 i = 0; i < count; ++i) MapsPut(&state->files.cutArena, state->files.cutPaths, StrCopy(&state->files.cutArena, paths[i]), true);
                state->files.cutSequence = PlatformClipboardSequence();
            }
        } break;
        case Prog_CommandKind_Paste: {
            ArrayStr files = {0};
            b32 cut = false;
            // A web address pasted without files is downloaded into the folder.
            String url = Prog_TrimSpaces(PlatformClipboardGetText(frame)), into = Prog__PasteFolder(state, frame);
            if (PlatformClipboardGetFiles(frame, &files, &cut)) Prog_TransferPaths(state, files.v, files.header.count, into, cut);
            else if (Prog_IsTorrent(url) && (Prog_IsWebUrl(url) || Prog_IsMagnet(url)) && !Prog_Distant(state) && !P_IsTrashFolder(state->tab.directory.path) &&
                     !StrIsEqual(state->tab.directory.path, Prog_ThisPC)) {
                // A magnet link or a .torrent's web address, whose .torrent Aria2 Next fetches for its files to be chosen in the inspector.
                Prog_StartTransfer(state, Prog_TransferOp_TorrentFetch, &url, 1, into, (String){0});
            } else if (Prog_IsWebUrl(url) && !Prog_Distant(state) && !P_IsTrashFolder(state->tab.directory.path) && !StrIsEqual(state->tab.directory.path, Prog_ThisPC)) {
                Prog_StartTransfer(state, Prog_TransferOp_Download, &url, 1, into, (String){0});
            }
            // Cut files pasted are no longer dimmed where they were.
            if (cut) {
                ArenaClear(&state->files.cutArena);
                state->files.cutPaths = (typeof(state->files.cutPaths)){0};
            }
        } break;
        case Prog_CommandKind_PasteLink: {
            ArrayStr files = {0};
            b32 cut = false;
            if (PlatformClipboardGetFiles(frame, &files, &cut)) Prog_LinkPaths(state, files.v, files.header.count, Prog__PasteFolder(state, frame));
        } break;
        case Prog_CommandKind_Trash:
            // In the bin, as in Explorer's, the key that trashes deletes for good, after asking.
            // So does the one on a server, which has no bin.
            if (!P_IsTrashFolder(folder) && !P_IsServerPath(folder)) {
                Prog_TrashPaths(state, paths, count, folder);
                break;
            }
            [[fallthrough]];
        case Prog_CommandKind_SelectionDelete: {
            // Where the system asks itself, the delete starts at once and its own confirmation comes first; elsewhere nothing is deleted
            // until the confirmation here is accepted.
            if (!count) break;
            if (P_DeleteAsks(folder)) {
                Prog_DeletePaths(state, paths, count, folder, true);
                break;
            }
            ArenaClear(&state->files.confirmArena);
            state->files.confirmPaths = ArenaPushArray(&state->files.confirmArena, count, String);
            for (u64 i = 0; i < count; ++i) state->files.confirmPaths[i] = StrCopy(&state->files.confirmArena, paths[i]);
            state->files.confirmCount = count;
            state->files.confirmingDelete = true;
            state->panel.filtering = false;
        } break;
        case Prog_CommandKind_Duplicate: {
            // Each copy goes next to its original, so an expanded listing duplicates the items of one folder at a time.
            u64 *rows = ArenaPushArray(frame, Max(count, (u64)1), u64);
            u64 rowCount = 0;
            for (u64 i = 0; i < state->tab.directory.count && rowCount < count; ++i) {
                if (state->tab.selectedCount ? state->tab.directory.entries[i].selected : i == state->tab.focusedRow) rows[rowCount++] = i;
            }
            String *names = ArenaPushArray(frame, Max(count, (u64)1), String);
            String folder = Prog_RowsFolder(state, frame, rows, &rowCount, names);
            for (u64 i = 0; i < rowCount; ++i) paths[i] = Prog_JoinPath(frame, folder, names[i]);
            Prog_TransferPaths(state, paths, rowCount, folder, false);
        } break;
        case Prog_CommandKind_CompressZip:
        case Prog_CommandKind_Compress7z: {
            // Named after the one item packed, or after the folder they are in, beside them.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->tab.directory.path)) break;
            String folder = Prog_ParentPath(paths[0]);
            String stem = count == 1 ? (P_IsDirectory(paths[0]) ? Prog_EntryLeaf(paths[0]) : Prog_NameStem(Prog_EntryLeaf(paths[0]))) : Prog_EntryLeaf(folder);
            String name = Prog_FreeName(frame, folder, stem.length ? stem : NoTr("Archive"), kind == Prog_CommandKind_CompressZip ? S(".zip") : S(".7z"));
            Prog_StartTransfer(state, Prog_TransferOp_Pack, paths, count, folder, name);
        } break;
        case Prog_CommandKind_ExtractHere:
        case Prog_CommandKind_ExtractToFolder: {
            if (count != 1 || Prog_Distant(state) || !Prog_IsArchiveName(paths[0])) break;
            String folder = Prog_ParentPath(paths[0]);
            b32 here = kind == Prog_CommandKind_ExtractHere;
            String name = here ? (String){0} : Prog_FreeName(frame, folder, Prog_NameStem(Prog_EntryLeaf(paths[0])), (String){0});
            Prog_StartTransfer(state, here ? Prog_TransferOp_ExtractHere : Prog_TransferOp_ExtractToFolder, paths, 1, folder, name);
        } break;
        case Prog_CommandKind_CompressVideo: {
            // The videos among the items, each compressed beside itself.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->tab.directory.path)) break;
            u64 videos = 0;
            for (u64 i = 0; i < count; ++i) if (Prog_IsVideo(paths[i])) paths[videos++] = paths[i];
            if (videos) Prog_StartTransfer(state, Prog_TransferOp_CompressVideo, paths, videos, Prog_ParentPath(paths[0]), (String){0});
        } break;
        case Prog_CommandKind_ConvertAudio: {
            // The audio files among the items, and those of the folders among them, which the job tells apart off this thread, each into the
            // format's folder beside it, or the one named for it; the job picks the format from the files it finds.
            // The card shows the folder the inspector's row shows for them.
            if (!count || Prog_Distant(state) || P_IsTrashFolder(state->tab.directory.path)) break;
            String named = StrMake((const char *)state->options.audioFolder, state->options.audioFolderLength);
            u32 format = state->inspector.bulk.count ? Prog_InspectorConvertFormat(state) : Prog_ConvertFormat(state->options.audioFormat, paths, count);
            String folder = Prog_AudioFolder(format, named);
            Prog_Transfer *transfer = Prog_StartTransfer(state, Prog_TransferOp_ConvertAudio, paths, count, Prog_ParentPath(paths[0]), named);
            if (transfer) {
                transfer->targetLength = (u32)Min(folder.length, sizeof(transfer->target));
                MemCopy(transfer->target, folder.value, transfer->targetLength);
            }
        } break;
        case Prog_CommandKind_DownloadTorrent: {
            // With Aria2 Next, whatever program the system opens torrents with.
            if (Prog_Distant(state) || P_IsTrashFolder(state->tab.directory.path)) break;
            for (u64 i = 0; i < count; ++i) if (Prog_IsTorrent(paths[i])) Prog_DownloadTorrentFile(state, paths[i]);
        } break;
        case Prog_CommandKind_CopyAsPath: {
            // Without a selection, the shown folder's path.
            if (!state->tab.selectedCount) {
                if (state->tab.directory.path.length && !StrIsEqual(state->tab.directory.path, Prog_ThisPC)) {
                    PlatformClipboardSetText(P_NativePath(frame, state->tab.directory.path));
                    state->panel.pathFlashTime = PlatformNowMicroseconds();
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
                state->panel.itemsFlashTime = PlatformNowMicroseconds();
            }
        } break;
        case Prog_CommandKind_CopyAsPathSmart: {
            String *shown = paths;
            u64 shownCount = count;
            if (!state->tab.selectedCount) {
                if (!state->tab.directory.path.length || StrIsEqual(state->tab.directory.path, Prog_ThisPC)) break;
                shown = &state->tab.directory.path;
                shownCount = 1;
            }
            PlatformClipboardSetText(Prog_QuotedPaths(frame, shown, shownCount));
            if (state->tab.selectedCount) state->panel.itemsFlashTime = PlatformNowMicroseconds();
            else state->panel.pathFlashTime = PlatformNowMicroseconds();
        } break;
        case Prog_CommandKind_CreateFolder:
        case Prog_CommandKind_CreateFile: {
            b32 folder = kind == Prog_CommandKind_CreateFolder;
            Prog_CreateItem(state, Prog__PasteFolder(state, frame), folder ? Tr("New folder") : Tr("New file"), folder);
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

function void Prog_OnSelectionToPanel(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading || state->files.renaming) return;
    u64 order[Prog_MaxPanels];
    u32 count = Prog_PanelsInOrder(state, 0, order, 0), at = count;
    for (u32 i = 0; i < count; ++i) if (order[i] == state->panels[state->activePanel].id) at = i;
    if (count < 2 || at == count) return;
    b32 next = command->kind == Prog_CommandKind_SelectionCopyNextPanel || command->kind == Prog_CommandKind_SelectionMoveNextPanel;
    b32 move = command->kind == Prog_CommandKind_SelectionMovePrevPanel || command->kind == Prog_CommandKind_SelectionMoveNextPanel;
    u32 target = Prog_PanelIndex(state, order[next ? (at + 1) % count : (at + count - 1) % count]);
    if (target == UINT32_MAX) return;
    String folder = target == state->currentPanel ? state->tab.directory.path : state->panels[target].tab.directory.path;
    String *paths = NULL;
    u64 selected = Prog_SelectedPaths(state, &state->frameArena, &paths);
    if (folder.length && !StrIsEqual(folder, state->tab.directory.path) && !StrIsEqual(folder, Prog_ThisPC)) {
        Prog_TransferPaths(state, paths, selected, folder, move);
    }
}

function void Prog_OnUndo(Prog_State *state, const Prog_Command *command) { if (!state->files.renaming) Prog_UndoLast(state); }
function void Prog_OnRedo(Prog_State *state, const Prog_Command *command) { if (!state->files.renaming) Prog_RedoLast(state); }

function void Prog_OnArchivePasswordButton(Prog_State *state, const Prog_Command *command)
{
    if (!state->files.passwordArchive.length) return;
    if (command->row == 1) {
        state->files.passwordDismissed = MapHashBytes(state->files.passwordArchive.value, state->files.passwordArchive.length);
        Prog_ClosePassword(state);
        return;
    }
    Prog_TryArchivePassword(state);
}

function void Prog_OnTransferAnswer(Prog_State *state, const Prog_Command *command)
{
    Prog_Transfer *transfer = command->row < Prog_MaxTransfers ? &state->files.transfers[command->row] : NULL;
    if (!transfer || !transfer->job || !atomic_load(&transfer->progress.asking) || command->target >= P_Conflict_Count) return;
    atomic_store(&transfer->progress.answer, (u32)command->target);
    if (transfer->answerAll) atomic_store(&transfer->progress.policy, (u32)command->target);
    atomic_store(&transfer->progress.asking, false);
}

function void Prog_OnTransferAnswerAll(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_MaxTransfers) state->files.transfers[command->row].answerAll = !state->files.transfers[command->row].answerAll;
}

function void Prog_OnTransferCancel(Prog_State *state, const Prog_Command *command)
{
    Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->files.transfers[command->row] : NULL;
    if (!transfer || !transfer->job) return;
    atomic_store(&transfer->progress.discard, true);
    P_RequestCancel(&transfer->job->cancelToken);
}

function void Prog_OnTransferReveal(Prog_State *state, const Prog_Command *command)
{
    Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->files.transfers[command->row] : NULL;
    if (!transfer || !transfer->job || transfer->opening) return;
    // What it writes there: what a copy or move brings, or what it reads beside its target, as a torrent's .torrent file or a video
    // being compressed; a download's file has no name yet.
    const Prog_TransferInput *input = transfer->job->input;
    String first = input->pathCount ? input->paths[0] : (String){0};
    b32 shown = first.length && (input->op == Prog_TransferOp_None || Prog_SamePath(Prog_ParentPath(first), input->path));
    Prog_Reveal(state, input->path, shown ? Prog_FolderName(first) : (String){0}, input->op == Prog_TransferOp_Torrent);
}

function void Prog_OnTransferPause(Prog_State *state, const Prog_Command *command)
{
    Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->files.transfers[command->row] : NULL;
    if (transfer && transfer->job) atomic_store(&transfer->progress.paused, !atomic_load(&transfer->progress.paused));
}

function void Prog_OnRename(Prog_State *state, const Prog_Command *command) { if (state->tab.hasFocus) Prog_BeginRename(state, state->tab.focusedRow); }
function void Prog_OnRenameCommit(Prog_State *state, const Prog_Command *command) { Prog_EndRename(state, true); }

function void Prog_OnRenameStep(Prog_State *state, const Prog_Command *command)
{
    if (!state->files.renaming) return;
    // The row being renamed, by its name, since a reload after the last rename may have moved it.
    String renamed = StrMake((const char *)state->files.renameFrom, state->files.renameFromLength);
    u64 at = UINT64_MAX;
    for (u64 i = 0; i < state->tab.viewCount && at == UINT64_MAX; ++i) {
        if (StrIsEqual(state->tab.directory.entries[state->tab.view[i]].file.name, renamed)) at = i;
    }
    Prog_EndRename(state, true);
    if (at == UINT64_MAX) return;
    b32 next = command->kind == Prog_CommandKind_RenameNext;
    if (next ? at + 1 >= state->tab.viewCount : at == 0) return;
    u64 row = state->tab.view[next ? at + 1 : at - 1];
    Prog_SelectRow(state, row, 0);
    Prog_BeginRename(state, row);
}

function void Prog_OnRenameInsert(Prog_State *state, const Prog_Command *command) { Prog_RenameInsert(state, command->kind); }
function void Prog_OnRenameCancel(Prog_State *state, const Prog_Command *command) { Prog_EndRename(state, false); }

function void Prog_OnRenameCaret(Prog_State *state, const Prog_Command *command)
{
    if (state->files.renaming) Prog_EditClick(&state->files.rename, (u32)command->row, command->mods, command->pressCount);
}

function void Prog_OnCopySelection(Prog_State *state, const Prog_Command *command)
{
    // The inspector's selected text, while it has some, rather than the files.
    String selected;
    // Not from the quick actions' button, row 1, which stands for the menu's Copy of the items.
    if (!command->row && Prog_InspectorSelection(state, &state->frameArena, &selected)) PlatformClipboardSetText(selected);
    else Prog_FileCommand(state, command->kind);
}

function void Prog_OnFileCommand(Prog_State *state, const Prog_Command *command) { Prog_FileCommand(state, command->kind); }

function void Prog_OnSelectionRestore(Prog_State *state, const Prog_Command *command)
{
    // Only the bin's items have somewhere to go back to.
    if (state->panel.loading || !P_IsTrashFolder(state->tab.directory.path)) return;
    String *paths = NULL;
    u64 count = Prog_SelectedPaths(state, &state->frameArena, &paths);
    if (count) Prog_RestorePaths(state, paths, count, state->tab.directory.path);
}

function void Prog_OnTrashRestoreAll(Prog_State *state, const Prog_Command *command)
{
    // The bin shown, else the system drive's.
    String bin = P_IsTrashFolder(state->tab.directory.path) ? state->tab.directory.path : P_TrashFolder(&state->frameArena);
    Prog_RestorePaths(state, NULL, 0, bin);
}

function void Prog_OnEmptyTrash(Prog_State *state, const Prog_Command *command)
{
    // Asked first, as a permanent delete is: by the system where it asks itself, else here.
    if (P_EmptyTrashAsks() || state->options.noTrashConfirm) {
        Prog_EmptyTrash(state, P_TrashFolder(&state->frameArena), !state->options.noTrashConfirm);
        return;
    }
    ArenaClear(&state->files.confirmArena);
    state->files.confirmPaths = ArenaPushArray(&state->files.confirmArena, 1, String);
    state->files.confirmPaths[0] = P_TrashFolder(&state->files.confirmArena);
    state->files.confirmCount = 1;
    state->files.confirmEmptyTrash = state->files.confirmingDelete = true;
    state->panel.filtering = false;
}

function void Prog_OnDeleteAnswer(Prog_State *state, const Prog_Command *command)
{
    if (state->files.confirmingDelete && command->kind == Prog_CommandKind_DeleteConfirm) {
        if (state->files.confirmEmptyTrash) Prog_EmptyTrash(state, state->files.confirmPaths[0], false);
        else Prog_DeletePaths(state, state->files.confirmPaths, state->files.confirmCount, state->tab.directory.path, false);
    }
    state->files.confirmingDelete = state->files.confirmEmptyTrash = false;
    state->files.confirmCount = 0;
    ArenaClear(&state->files.confirmArena);
}

function void Prog_OnDragSelection(Prog_State *state, const Prog_Command *command) { if (!state->files.dragging && !state->panel.loading) state->files.dragRequested = true; }

// What is in the bin is put back or deleted, not copied beside itself or renamed there.
function b32 Prog_CanDuplicate(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasItems(state, kind) && !P_IsTrashFolder(state->tab.directory.path); }

// Files on a server are worked on once they are copied here.
function b32 Prog_HasLocalItems(const Prog_State *state, Prog_CommandKind kind) { return Prog_CanDuplicate(state, kind) && !Prog_Distant(state); }
function b32 Prog_CanConvertAudio(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasLocalItems(state, kind) && state->programs.ffmpeg; }

function b32 Prog_CanExtract(const Prog_State *state, Prog_CommandKind kind)
{
    return Prog_HasFocusedItem(state, kind) && !Prog_Distant(state) && Prog_IsArchiveName(state->tab.directory.entries[state->tab.focusedRow].file.name);
}

function b32 Prog_CanRename(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasFocusedItem(state, kind) && !P_IsTrashFolder(state->tab.directory.path); }
function b32 Prog_IsRenaming(const Prog_State *state, Prog_CommandKind kind) { return state->files.renaming; }
function b32 Prog_CanRestore(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasItems(state, kind) && P_IsTrashFolder(state->tab.directory.path); }
function b32 Prog_CanSendToPanel(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasItems(state, kind) && Prog_HasPanels(state, kind); }
function b32 Prog_CanUndo(const Prog_State *state, Prog_CommandKind kind) { return state->files.undo.header.count != 0; }
function b32 Prog_CanRedo(const Prog_State *state, Prog_CommandKind kind) { return state->files.redo.header.count != 0; }
