// The background jobs: what each kind does on its worker, and what becomes of its result on the main thread.

// Devices.conf in the cache folder: the phones and cameras of the last full listing, a line each of a name and a type, a tab apart, for the
// next run's window to open with, rather than have their rows come in a moment later and move those after them.
#define Prog_DevicesFile S("Devices.conf")

function void Prog__RunJob(P_Job *job)
{
    const Prog_JobType *type = job->type;
    ProfileCall(type->name, type->run(job));
}

// A new job of `type` for the panel `owner`, or Prog_JobOwner_Window. Its input is made in its arena, with every string copied, as what the state
// has can be cleared while a worker reads it; then P_JobSubmit hands it over, and its input may only be read.
function P_Job *Prog_JobCreate(Prog_State *state, const Prog_JobType *type, u64 owner)
{
    P_Job *result = P_JobCreate(&state->queues[type->queue], Prog__RunJob);
    result->type = type;
    result->owner = owner;
    return result;
}

// The next job that is done, of the quick ones first.
function P_Job *Prog__NextDone(Prog_State *state)
{
    P_Job *result = NULL;
    for (u32 i = 0; i < Prog_Queue_Count && !result; ++i) result = P_JobTakeCompleted(&state->queues[i]);
    return result;
}

// Gives a finished job back to who asked for it: to its panel, or once that is closed, only for the state to let go of it. True when what is
// shown changed.
function b32 Prog__TakeJob(Prog_State *state, P_Job *job)
{
    const Prog_JobType *type = job->type;
    b32 result = false;
    u32 panel = job->owner == Prog_JobOwner_Window ? state->activePanel : Prog_PanelIndex(state, job->owner);
    if (panel != UINT32_MAX) {
        Prog_UsePanel(state, panel);
        result = type->done && type->done(state, job);
    } else if (type->gone) {
        type->gone(state, job);
    }
    P_JobRelease(job);
    return result;
}

function void Prog_DirectoryJob(P_Job *job)
{
    Prog_JobInput *input = job->input;
    if (input->kind == Prog_JobKind_Open || input->kind == Prog_JobKind_Rename) {
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        // A file inside an archive opens from its copy taken out.
        String copy = input->kind == Prog_JobKind_Open ? Prog_ArchiveCopy(&job->arena, input->path, input->progress, &job->cancelToken) : (String){0};
        String problem = input->kind == Prog_JobKind_Rename ? Prog_NameProblem(input->newName) : (String){0};
        if (!P_IsCancelled(&job->cancelToken)) {
            P_FileError refused = input->kind == Prog_JobKind_Rename && !problem.length ? P_NameError(&job->arena, input->newName) : (P_FileError){0};
            *error = input->explorer ? P_OpenFileExplorer(&job->arena, input->path)
                   : input->kind == Prog_JobKind_Open ? P_OpenPath(&job->arena, copy.length ? copy : input->path, (P_FileOrder){ input->sort, (b8)input->descending })
                                                      : problem.length ? (P_FileError){ 1, problem }
                                                      : refused.code ? refused
                                                      : P_RenamePath(&job->arena, input->path, input->name, input->newName);
        }
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Index) {
        // Lists folders for a few dozen milliseconds, several at once, and hands back what is inside them, so that it never holds the workers for long.
        Prog_Indexed *result = ArenaPushStruct(&job->arena, Prog_Indexed);
        ArrayStr names = {0};
        Prog_ArrayU32 parents = {0};
        Prog_ArrayFlag flags = {0};
        Prog_IndexSlice slice = { .input = input, .cancel = &job->cancelToken, .until = PlatformNowMicroseconds() + UINT64_C(30000) };
        slice.listings = ArenaPushArray(&job->arena, Max(input->pathCount, (u64)1), P_DirectoryResult);
        u32 lanes = Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes));
        P_RunLanes(lanes, Prog_IndexLane, &slice);
        u64 taken = Min((u64)atomic_load(&slice.next), input->pathCount);
        while (result->listed < taken && !P_IsCancelled(&job->cancelToken)) {
            String folder = input->paths[result->listed];
            const P_DirectoryResult *listing = &slice.listings[result->listed];
            u32 parent = input->entries[result->listed++];
            Scratch scratch = GetScratchEx(&job->arena);
            // A drive's root, where the file system's table can be read, as it can on NTFS with an administrator's rights, gives the whole
            // drive at once, its folders marked as listed; elsewhere its folders are listed one by one.
            P_VolumeTree tree = {0};
            b32 driveRoot = StrIsEqual(Prog_ParentPath(folder), folder);
            if (driveRoot && names.header.count < input->room && P_ReadVolumeTree(&job->arena, folder, input->room - names.header.count, &job->cancelToken, &tree)) {
                u64 first = input->indexBase + names.header.count;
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
        job->result = result;
        if (input->name.length && !P_IsCancelled(&job->cancelToken)) {
            // The file grows with every slice, in the order the entries join the index: the roots first, then what each slice found.
            Scratch scratch = GetScratchEx(&job->arena);
            u64 size = input->restart ? Prog_IndexFileMagic.length : 0;
            for (u32 pass = input->restart ? 0 : 1; pass < 2; ++pass) {
                for (u64 i = 0; i < (pass == 0 ? input->pathCount : result->count); ++i) size += 7 + Min((pass == 0 ? input->paths[i] : result->names[i]).length, (u64)UINT16_MAX);
            }
            u8 *text = ArenaPushArray(scratch.arena, Max(size, (u64)1), u8), *at = text;
            if (input->restart) {
                MemCopy(at, Prog_IndexFileMagic.value, Prog_IndexFileMagic.length);
                at += Prog_IndexFileMagic.length;
            }
            for (u32 pass = input->restart ? 0 : 1; pass < 2; ++pass) {
                for (u64 i = 0; i < (pass == 0 ? input->pathCount : result->count); ++i) {
                    String name = pass == 0 ? input->paths[i] : result->names[i];
                    u32 parent = pass == 0 ? UINT32_MAX : result->parents[i];
                    u16 length = (u16)Min(name.length, (u64)UINT16_MAX);
                    MemCopy(at, &parent, sizeof(parent));
                    at[4] = pass == 0 ? 0 : (u8)result->flags[i];
                    MemCopy(at + 5, &length, sizeof(length));
                    MemCopy(at + 7, name.value, length);
                    at += 7 + length;
                }
            }
            P_AppendFile(scratch.arena, input->name, StrMake((const char *)text, size), input->restart);
            ReleaseScratch(scratch);
        }
        return;
    }
    if (input->kind == Prog_JobKind_IndexLoad) {
        Prog_Indexed *result = ArenaPushStruct(&job->arena, Prog_Indexed);
        job->result = result;
        // Read whole, as a drive's index runs to many megabytes, past what P_ReadFile takes.
        String text = {0};
        u64 size = 0;
        if (!P_FileSize(input->name, &size) || !P_ReadFileAt(&job->arena, input->name, 0, size, &text) || text.length < Prog_IndexFileMagic.length ||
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
        i64 age = P_NowUnix() - P_FileModifiedTime(input->name);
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
        return;
    }
    if (input->kind == Prog_JobKind_IndexFinish) {
        b32 *kept = ArenaPushStruct(&job->arena, b32);
        *kept = !P_ReplaceFile(&job->arena, input->path, input->name).code;
        job->result = kept;
        return;
    }
    if (input->kind == Prog_JobKind_IndexRefresh) {
        P_DirectoryResult *listing = ArenaPushStruct(&job->arena, P_DirectoryResult);
        *listing = P_EnumerateDirectory(&job->arena, input->path, &job->cancelToken);
        job->result = listing;
        return;
    }
    if (input->kind == Prog_JobKind_GoTo) {
        Prog_GoToListed *result = ArenaPushStruct(&job->arena, Prog_GoToListed);
        // The window keeps what it shows alone.
        Arena drafts = {0};
        P_DirectoryResult listing = P_EnumerateDirectory(&drafts, input->path, &job->cancelToken);
        result->files = ArenaPushArrayNoZero(&job->arena, Max(listing.files.header.count, (u64)1), Prog_GoToFile);
        for (u32 pass = 0; pass < 2; ++pass) {
            for (u64 i = 0; i < listing.files.header.count; ++i) {
                const P_File *file = &listing.files.v[i];
                if ((file->kind == P_FileKind_Directory) != (pass == 0) || (file->hidden && !input->showHidden)) continue;
                // Whatever the folder, an item's path ends with its name.
                String path = Prog_JoinPath(&job->arena, input->path, file->name);
                b32 hidden = file->hidden || (file->name.length && file->name.value[0] == '.');
                result->files[result->count++] = (Prog_GoToFile){ path, (u32)(path.length - file->name.length), file->kind != P_FileKind_Directory, (b8)hidden };
            }
        }
        ArenaRelease(&drafts);
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Mount) {
        P_ServerReply *result = ArenaPushStruct(&job->arena, P_ServerReply);
        *result = P_ServerConnect(&job->arena, input->login, &job->cancelToken);
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_SshHosts) {
        Prog_SshHostsJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerOpen) {
        Prog_ServerOpenJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerSave) {
        Prog_ServerSaveJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_PickKey) {
        String *picked = ArenaPushStruct(&job->arena, String);
        *picked = P_PickFile(&job->arena, input->name, input->path, S("*"));
        job->result = picked;
        return;
    }
    if (input->kind == Prog_JobKind_Reveal) {
        String *real = ArenaPushStruct(&job->arena, String);
        if (!P_RealPath(&job->arena, input->path, real)) *real = input->path;
        job->result = real;
        return;
    }
    if (input->kind == Prog_JobKind_Fonts) {
        // Sorted by name, each family once, though a system lists some more than once.
        Prog_FontsListed *result = ArenaPushStruct(&job->arena, Prog_FontsListed);
        // Inter, which Lantern carries, whether the system has it or not.
        ArrayStr found = PlatformFontFamilies(&job->arena);
        String *names = ArenaPushArray(&job->arena, found.header.count + 1, String);
        u64 count = 0;
        for (u64 i = 0; i <= found.header.count; ++i) {
            String name = i < found.header.count ? found.v[i] : Prog_DefaultFont;
            u64 at = count;
            while (at && Prog_CompareNames(names[at - 1], name) > 0) --at;
            if ((at && Prog_EqualFolded(names[at - 1], name)) || !name.length || name.value[0] == '@') continue;
            MemMove(&names[at + 1], &names[at], (count - at) * sizeof(String));
            names[at] = name;
            ++count;
        }
        result->names = names;
        result->count = count;
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_FilesList) {
        // What the list would show of it, sorted as a list by name sorts it, folders first; This PC's drives in the system's order.
        Prog_FilesListed *result = ArenaPushStruct(&job->arena, Prog_FilesListed);
        if (StrIsEqual(input->path, Prog_ThisPC)) {
            P_ArrayPlace drives = P_Drives(&job->arena, false);
            result->items = ArenaPushArray(&job->arena, Max(drives.header.count, (u64)1), Prog_Entry);
            for (u64 i = 0; i < drives.header.count; ++i) {
                result->items[i] = (Prog_Entry){ .file = { .name = drives.v[i].path, .kind = P_FileKind_Directory }, .drive = true, .label = drives.v[i].name };
            }
            result->count = drives.header.count;
            job->result = result;
            return;
        }
        String archive = {0}, inner = {0};
        P_DirectoryResult listing = Prog_ResolveArchive(&job->arena, input->path, &archive, &inner, &job->cancelToken) ? P_EnumerateArchive(&job->arena, archive, inner, &job->cancelToken)
                                                                                 : P_EnumerateDirectory(&job->arena, input->path, &job->cancelToken);
        u64 count = listing.files.header.count, kept = 0;
        Prog_Entry *entries = ArenaPushArray(&job->arena, Max(count, (u64)1), Prog_Entry), *sorted = ArenaPushArrayNoZero(&job->arena, Max(count, (u64)1), Prog_Entry);
        for (u64 i = 0; i < count; ++i) {
            const P_File *file = &listing.files.v[i];
            if ((input->showHidden || !file->hidden) && (input->showSystem || !file->system)) entries[kept++].file = *file;
        }
        result->items = Prog_SortEntries(entries, sorted, kept, Prog_Sort_Name, false, Prog_FolderSort_First, &job->cancelToken);
        result->count = result->items ? kept : 0;
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Measure) {
        Prog_Measured *result = ArenaPushStruct(&job->arena, Prog_Measured);
        result->totals = ArenaPushArray(&job->arena, Max(input->rowCount, (u64)1), P_DirectoryTotals);
        job->result = result;
        // All of them at once, so that small ones are done while a big one is still walked, and their rows show the totals so far meanwhile.
        String *paths = ArenaPushArray(&job->arena, Max(input->rowCount, (u64)1), String);
        for (u64 i = 0; i < input->rowCount; ++i) paths[i] = Prog_JoinPath(&job->arena, input->path, input->names[i]);
        b32 finished = false;
        ProfileScope("MeasureTrees") finished = Prog_MeasureTrees(paths, input->rowCount, input->trees, &job->cancelToken);
        if (!finished) return;
        for (u64 i = 0; i < input->rowCount; ++i) result->totals[i] = Prog_TreeTotalsTaken(&input->trees[i], true);
        result->count = input->rowCount;
        return;
    }
    if (input->kind == Prog_JobKind_Transfer || input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete || input->kind == Prog_JobKind_EmptyTrash ||
        input->kind == Prog_JobKind_Restore || input->kind == Prog_JobKind_BinWait) {
        Prog_Transferred *result = ArenaPushStruct(&job->arena, Prog_Transferred);
        P_FileError *error = &result->error;
        if (P_IsCancelled(&job->cancelToken)) {
        } else if (input->kind == Prog_JobKind_Transfer) {
            ProfileScope("TransferItems") *error = Prog_RunTransfer(&job->arena, input, &result->placed, &job->cancelToken);
            // Compressed videos are measured for the notice of how much smaller they came out.
            for (u64 i = 0; input->transferOp == Prog_TransferOp_CompressVideo && i < result->placed.header.count && i < input->pathCount; ++i) {
                u64 before = 0, after = 0;
                if (P_FileSize(input->paths[i], &before) && P_FileSize(result->placed.v[i], &after)) {
                    result->sizeBefore += before;
                    result->sizeAfter += after;
                }
            }
        } else if (input->kind == Prog_JobKind_Delete) {
            ProfileScope("DeleteItems") *error = P_DeleteItems(&job->arena, input->paths, input->pathCount, input->confirm, &job->cancelToken);
        } else if (input->kind == Prog_JobKind_EmptyTrash) {
            ProfileScope("EmptyTrash") *error = P_EmptyTrash(&job->arena, input->confirm);
        } else if (input->kind == Prog_JobKind_Restore) {
            ProfileScope("RestoreTrash") *error = P_RestoreTrash(&job->arena, input->path, input->paths, input->pathCount);
        } else if (input->kind == Prog_JobKind_BinWait) {
            P_WaitGone(input->paths, input->pathCount, 10000);
        } else {
            ProfileScope("TrashItems") *error = P_TrashItems(&job->arena, input->paths, input->pathCount);
        }
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Undo) {
        // Each step is reversed with the operations that made it; a moved item that went under another name gets its old one back.
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        Prog_Undo *undo = &input->undo;
        if (undo->kind == Prog_UndoKind_Rename && undo->count == 1) {
            *error = P_RenamePath(&job->arena, Prog_ParentPath(undo->to[0]), Prog_EntryLeaf(undo->to[0]), Prog_EntryLeaf(undo->from[0]));
        } else if ((undo->kind == Prog_UndoKind_Create || undo->kind == Prog_UndoKind_Copy) && !input->redo) {
            String *paths = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
            u64 count = 0;
            for (u64 i = 0; i < undo->count; ++i) if (undo->to[i].length) paths[count++] = undo->to[i];
            if (count) *error = P_TrashItems(&job->arena, paths, count);
        } else if (undo->kind == Prog_UndoKind_Trash && input->redo) {
            *error = P_TrashItems(&job->arena, undo->to, undo->count);
        } else if (undo->kind == Prog_UndoKind_Trash || undo->kind == Prog_UndoKind_Create || undo->kind == Prog_UndoKind_Copy) {
            // Each item from the bin by where it was, the one deleted last where it holds several from the same place.
            // That is what was trashed, on undo, and on redo what was made or copied, which undoing it sent there, as Explorer's Redo makes them again.
            // An item from another drive, or on Linux from another file system, went to a bin of its own there, so each is read and restored from in turn.
            String *bins = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
            // An item merged into a folder there before has no path, nor a bin to read.
            for (u64 i = 0; i < undo->count; ++i) bins[i] = undo->to[i].length ? P_TrashFolderOf(&job->arena, undo->to[i]) : (String){0};
            String *names = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
            b8 *back = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), b8);
            u64 *which = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), u64);
            u64 foundAll = 0;
            for (u64 first = 0; first < undo->count && !error->code; ++first) {
                b32 seen = false;
                for (u64 j = 0; j < first && !seen; ++j) seen = StrIsEqual(bins[j], bins[first]);
                if (seen || !bins[first].length) continue;
                P_ArrayTrashed binned = P_ListTrash(&job->arena, bins[first], &job->cancelToken);
                u64 found = 0;
                for (u64 i = first; i < undo->count; ++i) {
                    if (!StrIsEqual(bins[i], bins[first])) continue;
                    const P_Trashed *best = NULL;
                    for (u64 b = 0; b < binned.header.count; ++b) {
                        const P_Trashed *item = &binned.v[b];
                        if (!Prog_SamePath(Prog_JoinPath(&job->arena, item->original, item->name), undo->to[i])) continue;
                        if (!best || item->deletedTimeUnix > best->deletedTimeUnix) best = item;
                    }
                    if (best) which[found] = i, names[found++] = best->file.name;
                }
                if (found) *error = P_RestoreTrash(&job->arena, bins[first], names, found);
                for (u64 k = 0; k < found && !error->code; ++k) back[which[k]] = true;
                foundAll += found;
            }
            if (!foundAll && !error->code) *error = (P_FileError){ 1, TrMark("They are no longer in the bin") };
            // Only what came back goes on the other stack, as the rest is not there to send to the bin again, from the bins before one that failed too.
            u64 kept = 0;
            for (u64 i = 0; i < undo->count; ++i) if (back[i]) undo->to[kept++] = undo->to[i];
            undo->count = kept;
        } else if (undo->kind == Prog_UndoKind_Move) {
            for (u64 i = 0; i < undo->count && !error->code; ++i) {
                if (!undo->to[i].length || !undo->from[i].length || StrIsEqual(undo->to[i], undo->from[i])) continue;
                String folder = Prog_ParentPath(undo->from[i]);
                ArrayStr placed = {0};
                *error = P_TransferItems(&job->arena, &undo->to[i], 1, folder, true, NULL, &placed, &job->cancelToken);
                String back = placed.header.count ? Prog_EntryLeaf(placed.v[0]) : (String){0}, name = Prog_EntryLeaf(undo->from[i]);
                if (!error->code && back.length && !StrIsEqual(back, name)) *error = P_RenamePath(&job->arena, folder, back, name);
            }
        }
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Git) {
        Prog_GitStatus *result = ArenaPushStruct(&job->arena, Prog_GitStatus);
        *result = Prog_FindGitStatus(&job->arena, input->path);
        job->result = result;
        return;
    }
    // Fetched or not, as one that failed would only fail again soon; nothing comes of it but the status asked again.
    // Quitting stops it, unlike a pull or a switch, as the closed program would otherwise go on while the network stalls and save its lists over a later run's.
    // A fetch holds the repository's locks only in the moment it writes the refs it got.
    // The upkeep git may run after a fetch, which takes locks of its own, is left to the user's own git commands.
    if (input->kind == Prog_JobKind_GitFetch) {
        String quiet[Prog_GitQuietCount], fetching[Prog_GitDistrustMost + 6], said = {0};
        u32 count = 0;
        fetching[count++] = S("git");
        count += Prog_GitDistrust(&job->arena, input->path, true, fetching + count);
        fetching[count++] = S("fetch");
        fetching[count++] = S("--quiet");
        fetching[count++] = S("--no-auto-gc");
        fetching[count++] = S("--upload-pack=git-upload-pack");
        u32 quietCount = Prog_GitQuiet(&job->arena, input->path, true, quiet);
        P_RunCommandWith(&job->arena, input->path, fetching, count, quiet, quietCount, 120000, &said, true, &job->cancelToken);
        return;
    }
    // The repositories among `names`, with their branches, or with `offset` set how many tracked files each has changed: untracked ones
    // are left out, which keeps a status of a big repository quick.
    if (input->kind == Prog_JobKind_Repos) {
        Prog_Repos *result = ArenaPushStruct(&job->arena, Prog_Repos);
        for (u64 i = 0; i < input->rowCount && !P_IsCancelled(&job->cancelToken); ++i) {
            String folder = Prog_JoinPath(&job->arena, input->path, input->names[i]), head = {0};
            if (!Prog_ReadGitHead(&job->arena, folder, &head)) continue;
            Prog_Repo repo = { .branch = Prog_GitBranch(head), .changes = -1, .ahead = -1, .behind = -1 };
            String status[Prog_GitStatusMost], changes = {0};
            u32 statusCount = input->offset ? Prog_GitStatusCommand(&job->arena, folder, S("--untracked-files=no"), status) : 0;
            if (input->offset && P_RunCommand(&job->arena, folder, status, statusCount, 4000, &changes, false)) {
                Prog_GitStatus counted = {0};
                Prog_ReadGitChanges(&job->arena, folder, folder, changes, &counted);
                repo.changes = (i32)counted.changes;
            }
            String commits[] = { S("git"), S("rev-list"), S("--left-right"), S("--count"), S("HEAD...@{upstream}") }, counts = {0};
            u64 ahead = 0, behind = 0;
            if (input->offset && P_RunCommand(&job->arena, folder, commits, CArrayCount(commits), 3000, &counts, false) && Prog_TakeNumber(&counts, &ahead) &&
                Prog_TakeNumber(&counts, &behind)) {
                repo.ahead = (i32)Min(ahead, (u64)INT32_MAX);
                repo.behind = (i32)Min(behind, (u64)INT32_MAX);
            }
            MapsPut(&job->arena, *result, input->names[i], repo);
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_SidebarTree) {
        P_DirectoryResult listed = P_EnumerateDirectory(&job->arena, input->path, &job->cancelToken);
        u64 total = listed.files.header.count, count = 0;
        input->names = ArenaPushArray(&job->arena, Max(total, (u64)1), String);
        input->rows = ArenaPushArray(&job->arena, Max(total, (u64)1), u64);
        for (u64 i = 0; i < total; ++i) {
            const P_File *file = &listed.files.v[i];
            if (file->kind != P_FileKind_Directory) continue;
            input->names[count] = file->name;
            input->rows[count++] = (file->hidden ? 1u : 0u) | (file->system ? 2u : 0u);
        }
        Prog_SortNames(&job->arena, input->names, input->rows, count);
        input->rowCount = count;
        job->result = listed.errorCode || listed.cancelled ? NULL : input;
        return;
    }
    // Which of the recents at `names` are gone: kept first in `names` and `rows`, as many as `rowCount` then says.
    if (input->kind == Prog_JobKind_RecentsCheck) {
        u64 gone = 0;
        for (u64 i = 0; i < input->rowCount && !P_IsCancelled(&job->cancelToken); ++i) {
            // One on a server is not looked for, which would have to connect to it.
            if (!P_IsServerPath(input->names[i]) && !P_PathExists(input->names[i])) input->names[gone] = input->names[i], input->rows[gone++] = input->rows[i];
        }
        input->rowCount = gone;
        job->result = input;
        return;
    }
    // The local branches of the repository `path` is in, a line each, sorted by git.
    if (input->kind == Prog_JobKind_GitBranches) {
        ArrayStr *result = ArenaPushStruct(&job->arena, ArrayStr);
        String arguments[] = { S("git"), S("for-each-ref"), S("--format=%(refname:short)"), S("refs/heads/") }, listed = {0};
        if (P_RunCommand(&job->arena, input->path, arguments, CArrayCount(arguments), 5000, &listed, false)) {
            ArrayStr lines = StrSplit(&job->arena, listed, '\n');
            for (u64 i = 0; i < lines.header.count; ++i) {
                String line = lines.v[i];
                while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
                if (line.length) ArrayPush(&job->arena, *result, line);
            }
        }
        job->result = result;
        return;
    }
    // Switching branch never forces it: git carries changes not committed along, and refuses, changing nothing, where they would be
    // overwritten, which its message then says.
    // A pull only ever moves the branch forward, never merging or rebasing; git refuses, changing nothing, where it cannot.
    // Quitting waits for either rather than stopping it halfway, which could leave the repository locked or its files half changed.
    if (input->kind == Prog_JobKind_GitSwitch || input->kind == Prog_JobKind_GitPull) {
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        b32 pull = input->kind == Prog_JobKind_GitPull;
        String switching[] = { S("git"), S("switch"), input->name }, pulling[] = { S("git"), S("pull"), S("--ff-only"), S("--quiet") }, said = {0};
        String quiet[Prog_GitQuietCount];
        u32 quietCount = Prog_GitQuiet(&job->arena, input->path, pull, quiet);
        if (!P_RunCommandWith(&job->arena, input->path, pull ? pulling : switching, pull ? CArrayCount(pulling) : CArrayCount(switching), quiet, quietCount,
                              pull ? 120000 : 15000, &said, true, NULL)) {
            // Its lines and their tabs as one line for the status bar, without git's hints on what to do instead.
            StrBuilder kept = {0};
            for (u64 at = 0; at < said.length;) {
                Index end = StrIndexChar(StrFrom(said, at), '\n', SSF_CountOnFail);
                String line = StrFromTo(said, at, (i64)Min(at + end.value + 1, said.length));
                at += end.value + 1;
                if (!(line.length >= 5 && StrIsEqual(StrFromTo(line, 0, 5), S("hint:")))) StrBuildStr(&job->arena, &kept, line);
            }
            said = kept.buffer;
            StrBuilder message = {0};
            for (u64 i = 0; i < said.length; ++i) {
                char c = said.value[i] == '\n' || said.value[i] == '\r' || said.value[i] == '\t' ? ' ' : said.value[i];
                if (c == ' ' && (!message.buffer.length || message.buffer.value[message.buffer.length - 1] == ' ')) continue;
                StrBuildChar(&job->arena, &message, c);
            }
            String text = message.buffer;
            while (text.length && text.value[text.length - 1] == ' ') --text.length;
            *error = (P_FileError){ 1, text.length ? text : pull ? TrMark("git could not pull") : S("git could not switch") };
        }
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Create) {
        Prog_Created *result = ArenaPushStruct(&job->arena, Prog_Created);
        result->error = P_CreateItem(&job->arena, input->path, input->name, input->folder, &result->name);
        job->result = result;
        return;
    }
    // Shortcuts to the pasted files, the last one's name kept to be selected.
    if (input->kind == Prog_JobKind_Link) {
        Prog_Created *result = ArenaPushStruct(&job->arena, Prog_Created);
        for (u64 i = 0; i < input->pathCount && !result->error.code && !P_IsCancelled(&job->cancelToken); ++i) {
            result->error = P_CreateLink(&job->arena, input->path, input->paths[i], &result->name);
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Places) {
        Prog_Places *result = ArenaPushStruct(&job->arena, Prog_Places);
        ProfileScope("ListPlaces") {
            ProfileScope("UserPlaces") result->places = P_UserPlaces(&job->arena);
            ProfileScope("Drives") result->drives = P_Drives(&job->arena, input->opening);
            Prog_RememberDevices(&job->arena, input, result);
            ProfileScope("PathRoots") result->roots = P_PathRoots(&job->arena);
            ProfileScope("SearchPlaces") result->searched = P_SearchPlaces(&job->arena);
            if (input->pinned) ProfileScope("PinnedFolders") result->pinned = P_PinnedFolders(&job->arena), result->pinnedRead = true;
            if (input->clouds) ProfileScope("CloudPlaces") result->clouds = P_CloudPlaces(&job->arena), result->cloudsRead = true;
            for (u64 i = 0; i < input->pathCount; ++i) if (!P_PathExists(input->paths[i])) ArrayPush(&job->arena, result->missing, input->paths[i]);
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_UpdateCheck) {
        // With curl, which comes with Windows 10 and later and with Linux desktops; what it found is kept for the next runs.
        Prog_LatestRelease *result = ArenaPushStruct(&job->arena, Prog_LatestRelease);
        String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("20"), S("-H"), S("Accept: application/vnd.github+json"), S("-H"), S("User-Agent: Lantern"), input->name };
        String answer = {0};
        if (P_RunCommand(&job->arena, Prog_ParentPath(input->path), arguments, CArrayCount(arguments), 30000, &answer, false)) *result = Prog_ParseRelease(&job->arena, answer);
        if (result->fetched) {
            result->notify = Prog_VersionNewer(result->version, S(LANTERN_VERSION)) && !StrIsEqual(result->version, input->newName);
            P_WriteFile(&job->arena, input->path, Prog_UpdateText(&job->arena, P_NowUnix(), result, result->notify ? result->version : input->newName));
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_UpdateInstall) {
        // The archive comes down into a folder in this run's own, and the executable in it takes the running one's place.
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        String run = P_RunFolder(&job->arena), created = {0};
        *error = run.length ? P_CreateItem(&job->arena, run, NoTr("Update"), true, &created) : (P_FileError){ 1, TrMark("There is no folder to download into.") };
        String folder = Prog_JoinPath(&job->arena, run, created), archive = Prog_JoinPath(&job->arena, folder, Prog_FolderName(input->name)), output = {0};
        String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("600"), S("-o"), archive, input->name };
        if (!error->code && !P_RunCommand(&job->arena, folder, arguments, CArrayCount(arguments), 660000, &output, true)) *error = (P_FileError){ 1, TrMark("The download failed.") };
#if defined(_WIN32)
        String inner = {0}, name = S("Lantern.exe");
#else
        String inner = StrFormat(&job->arena, "lantern-%S", input->newName), name = S("lantern");
#endif
        if (!error->code) *error = P_ExtractArchive(&job->arena, archive, inner, &name, 1, folder, NULL, &job->cancelToken);
        String executable = Prog_JoinPath(&job->arena, folder, name);
        if (!error->code && !P_PathExists(executable)) *error = (P_FileError){ 1, TrMark("The download holds no Lantern for this system.") };
        if (!error->code) *error = P_ReplaceExecutable(&job->arena, input->path, executable);
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Shares) {
        // Each server's shares but those a network drive already stands for.
        P_ArrayPlace *result = ArenaPushStruct(&job->arena, P_ArrayPlace);
        ProfileScope("ListShares") {
            for (u64 s = 0; s < input->pathCount && !P_IsCancelled(&job->cancelToken); ++s) {
                P_ArrayPlace shares = P_ServerShares(&job->arena, input->paths[s], &job->cancelToken);
                for (u64 i = 0; i < shares.header.count; ++i) {
                    b32 mapped = false;
                    for (u64 m = 0; m < input->rowCount && !mapped; ++m) mapped = Prog_EqualFolded(input->names[m], shares.v[i].path);
                    if (!mapped) ArrayPush(&job->arena, *result, shares.v[i]);
                }
            }
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Save) {
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        *error = P_WriteFile(&job->arena, input->path, input->name);
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Programs) {
        b8 *found = ArenaPushArray(&job->arena, 2, b8);
        found[0] = P_ProgramFound(S("ffmpeg")) > 0;
        found[1] = P_ProgramFound(S("aria2-next")) > 0;
        job->result = found;
        return;
    }
    if (input->kind == Prog_JobKind_TorrentProgress) {
        Prog_TorrentProgress *result = ArenaPushStruct(&job->arena, Prog_TorrentProgress);
        result->done = ArenaPushArray(&job->arena, input->pathCount + 1, u64);
        result->exists = ArenaPushArray(&job->arena, input->pathCount + 1, b8);
        String resume = {0};
        result->under = input->path.length && P_ReadFile(&job->arena, input->path, &resume) && Prog_TorrentResumeDone(resume, input->sizes, input->pathCount, result->done);
        for (u64 i = 0; !result->under && i < input->pathCount; ++i) result->exists[i] = (b8)P_PathExists(input->paths[i]);
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_LongPaths) {
        P_SetLongPaths(input->confirm);
        return;
    }
    if (input->kind == Prog_JobKind_ArchivePassword) {
        b32 *opens = ArenaPushStruct(&job->arena, b32);
        *opens = P_ArchiveCheckPassword(input->path, input->name, &job->cancelToken);
        job->result = opens;
        return;
    }
}

function b32 Prog_TakeCompletions(Prog_State *state)
{
    b32 changed = false;
    u64 now = PlatformNowMicroseconds();
    Prog_EnsurePanel(state);
    u32 active = state->activePanel;
    // Saved settings apply at once.
    // The index is written into the same folder while a walk goes on, so only a change to the settings or the schemes applies them again.
    if (P_DirectoryWatchTakeChanged(&state->configWatch)) {
        // A language file made or taken away there changes the Language choices.
        Prog_ListLanguages(state);
        Scratch scratch = GetScratch();
        String text = {0};
        if (Prog_SettingsHash(state, &text, scratch.arena) != state->settingsHash) {
            Prog_ReloadSettingsFile(state);
            changed = true;
        }
        ReleaseScratch(scratch);
    }
    // Every panel watches its folder.
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        if (P_DirectoryWatchTakeChanged(&state->watch)) state->watchDirty = true;
        for (u32 i = 0; i < state->treeWatches.count; ++i) {
            if (P_DirectoryWatchTakeChanged(&state->treeWatches.v[i])) state->watchDirty = true;
        }
        // A Miller column whose folder changed is listed again while it shows, else once it shows again.
        for (u32 i = 0; state->millerColumns && i < Prog_MillerSlots; ++i) {
            Prog_MillerColumn *column = &state->millerColumns->v[i];
            if (P_DirectoryWatchTakeChanged(&column->watch)) {
                column->stale = true;
                changed = true;
            }
        }
        // A change in the repository asks for its status again, at most every second and a half, as a build writes into it for a while.
        if (P_DirectoryWatchTakeChanged(&state->gitWatch) | P_DirectoryWatchTakeChanged(&state->gitDirWatch)) state->gitDirty = true;
        if (state->gitDirty && !state->gitJob && state->git.root.length) {
            if (now - state->gitTime >= 1500000) {
                state->gitDirty = false;
                Prog_RequestGitStatus(state, state->directory.path);
            } else {
                Prog_WakeAt(state, state->gitTime + 1500000);
            }
        }
        // A change while the folder is being listed reloads it once that is done, which wakes the window. A folder that keeps changing is
        // left alone for four times as long as its last listing took, two seconds at most unless that took longer, so that a big one is not
        // listed over and over.
        if (state->watchDirty && !state->directoryJob) {
            u64 next = state->listStarted + state->listTook + Min(state->listTook * 4, Max(state->listTook, (u64)2000000));
            if (now >= next) {
                state->watchDirty = false;
                Prog_Reload(state);
            } else {
                Prog_WakeAt(state, next);
            }
        }
        // An expanded listing shows the rows found so far while its walk goes on.
        Prog_ListInput *walking = state->directoryJob ? state->directoryJob->input : NULL;
        if (walking && walking->partial) {
            Prog_Partial *partial = walking->partial;
            P_MutexLock(&partial->mutex);
            b32 ready = partial->ready;
            Arena arena = partial->arena;
            Prog_Directory listed = partial->directory;
            partial->ready = false;
            partial->arena = (Arena){0};
            P_MutexUnlock(&partial->mutex);
            if (ready) {
                Prog_TakePartial(state, &listed, arena);
                changed = true;
            }
        }
    }
    Prog_UsePanel(state, active);
    // GitHub is asked for a newer release at most once a day, by the main window.
    if (state->checkUpdates && !state->opening && !state->separateWindow && !state->updateJob && state->cacheDirectory.length && P_NowUnix() - state->updateChecked >= 86400) {
        Prog_CheckForUpdates(state, false);
    }
    // A new version in place starts, as this one quits, once the copies and downloads under way are done.
    if (state->updateReady) {
        b32 busy = false;
        for (u32 i = 0; i < Prog_TransferSlots; ++i) busy |= state->transfers[i].job != NULL;
        busy |= Prog_OpenedUnsent(state, NULL) != 0;
        if (!busy) {
            state->updateReady = false;
            P_FileError error = P_Restart(&state->frameArena, state->updateExecutable);
            if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't start the new Lantern"), error.message);
            else PlatformWindowClose();
        }
    }
    Prog_TreeUpdate(state);
    // Drives are listed again every few seconds while the sidebar shows them, and at once when the system tells of one coming or going.
    if ((state->placesWanted || state->drivesChanged) && !state->placesJob && (state->drivesChanged || !state->placesTime || now - state->placesTime >= Millions(5))) {
        b32 clouds = !state->cloudsRead || state->drivesChanged;
        state->drivesChanged = false;
        state->placesTime = now;
        P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
        input->panel = Prog_PanelId(state);
        input->kind = Prog_JobKind_Places;
        // The pinned folders are read less often, as asking the shell for them takes longer than listing the drives.
        input->pinned = state->pinnedPlaces && (!state->pinnedTime || now - state->pinnedTime >= Prog_PinnedMicroseconds);
        if (input->pinned) state->pinnedTime = now;
        input->clouds = clouds;
        input->opening = state->opening && !state->places.header.count;
        if (state->cacheDirectory.length) input->name = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_DevicesFile);
        input->devicesHash = state->devicesHash;
        state->cloudsRead = true;
        input->pathCount = state->bookmarks.header.count;
        input->paths = ArenaPushArray(&job->arena, Max(input->pathCount, (u64)1), String);
        for (u64 i = 0; i < input->pathCount; ++i) input->paths[i] = StrCopy(&job->arena, state->bookmarks.v[i]);
        job->input = input;
        state->placesJob = job;
        P_JobSubmit(job);
    }
    // The index starts from the drives the first time Go To searches them, Alt+E, and walks on a slice at a time, while the last run's is
    // read to search meanwhile; a walk of every drive would take the disk and the processor from everything else for minutes.
    Prog_Index *index = &state->index;
    if (!state->indexStarted && state->gotoDrives && state->drives.header.count) {
        state->indexStarted = true;
        for (u64 i = 0; i < state->drives.header.count; ++i) {
            String root = state->drives.v[i].path;
            if (!root.length) continue;
            Prog_IndexAdd(index, root, UINT32_MAX, 0);
        }
        if (state->cacheDirectory.length) {
            P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
            Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
            input->kind = Prog_JobKind_IndexLoad;
            input->name = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
            job->input = input;
            state->indexLoadJob = job;
            P_JobSubmit(job);
        }
    }
    // The index waits while a panel walks a tree, which wants the disk to itself.
    b32 walking = state->directoryJob && ((Prog_ListInput *)state->directoryJob->input)->expanded;
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (i != state->currentPanel && state->panels[i].directoryJob) walking |= ((Prog_ListInput *)state->panels[i].directoryJob->input)->expanded;
    }
    if (state->indexStarted && !state->indexDone && !state->indexJob && !state->indexLoadJob && !walking) {
        // The next folders to list, past the files among them.
        u32 batch[4096];
        u64 batchCount = 0, at = state->indexAt;
        for (; at < index->count && batchCount < CArrayCount(batch); ++at) {
            if (!(index->flags[at] & (Prog_IndexFlag_File | Prog_IndexFlag_Listed))) batch[batchCount++] = (u32)at;
        }
        state->indexAt = batchCount ? batch[0] : at;
        if (!batchCount || index->count >= Prog_MaxIndexed) {
            state->indexDone = state->indexKnown = true;
            state->indexSaved = false;
            ArenaRelease(&state->indexTouchedArena);
            state->indexTouched = (ArrayStr){0};
            Prog_IndexLink(index);
            // The walk replaces the last run's, on disk too.
            Prog_IndexRelease(&state->savedIndex);
            if (state->cacheDirectory.length) {
                P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->kind = Prog_JobKind_IndexFinish;
                input->name = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
                input->path = StrFormat(&job->arena, "%S.walk", input->name);
                job->input = input;
                P_JobSubmit(job);
            }
        } else {
            P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
            Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
            input->kind = Prog_JobKind_Index;
            input->pathCount = batchCount;
            input->paths = ArenaPushArray(&job->arena, batchCount, String);
            input->entries = ArenaPushArray(&job->arena, batchCount, u32);
            for (u64 i = 0; i < batchCount; ++i) {
                input->entries[i] = batch[i];
                input->paths[i] = Prog_IndexPath(&job->arena, index, batch[i]);
            }
            input->room = Prog_MaxIndexed - index->count;
            input->indexBase = index->count;
            input->restart = batch[0] == 0;
            if (state->cacheDirectory.length) input->name = StrFormat(&job->arena, "%S.walk", Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile));
            job->input = input;
            state->indexJob = job;
            P_JobSubmit(job);
        }
    }
    Prog_RestIndex(state, now);
    changed |= Prog_ServersTick(state, now);
    changed |= Prog_OpenedTick(state, now);
    u64 fetched = 0, pulled = 0;
    String fetchedRoot = {0}, pulledRoot = {0};
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) {
        if (job->type) {
            changed |= Prog__TakeJob(state, job);
            continue;
        }
        Prog_JobInput *input = job->input;
        // Results about a panel's folder go to that panel, and are dropped once it is closed.
        b32 windowWide = input->kind == Prog_JobKind_TorrentProgress || input->kind == Prog_JobKind_Icons || input->kind == Prog_JobKind_GoTo || input->kind == Prog_JobKind_Index || input->kind == Prog_JobKind_Places || input->kind == Prog_JobKind_SidebarTree || input->kind == Prog_JobKind_Save || input->kind == Prog_JobKind_LongPaths || input->kind == Prog_JobKind_IndexRefresh || input->kind == Prog_JobKind_ArchivePassword ||
                         (input->kind == Prog_JobKind_FilesList && !input->miller) || input->kind == Prog_JobKind_Fonts;
        u32 owner = windowWide || !input->panel ? state->activePanel : Prog_PanelIndex(state, input->panel);
        // What the window keeps of a job, a transfer card, the pull button or the fetch under way, lets go of it first.
        // One whose panel is closed then leaves none of them behind.
        for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->transfers[i].job == job) state->transfers[i].job = NULL;
        // A torrent's download that is over, done, failed or stopped, is not started again by the next run, which one a quit cut short is, and
        // the next one waiting takes its slot.
        if (input->kind == Prog_JobKind_Transfer && input->transferOp == Prog_TransferOp_Torrent) {
            Prog_NoteTorrent(state, input->paths[0], (String){0}, false);
            Prog_StartWaitingTorrents(state);
        }
        if (state->torrentProgressJob == job) state->torrentProgressJob = NULL;
        // Undo and Redo pressed while it ran are taken along, and dropped with its panel.
        u32 moreUndo = 0;
        b32 overtaken = false;
        u64 overtakenAt = 0;
        if (state->undoJob == job) {
            state->undoJob = NULL, moreUndo = state->undoMore, state->undoMore = 0;
            overtaken = state->undoOvertaken, overtakenAt = state->undoOvertakenAt, state->undoOvertaken = false;
        }
        if (state->gitPullJob == job) pulled = state->gitPullHash, pulledRoot = StrCopy(&state->frameArena, input->name), state->gitPullJob = NULL;
        if (state->gitFetchJob == job) fetched = state->gitFetchHash, fetchedRoot = StrCopy(&state->frameArena, input->path), state->gitFetchJob = NULL;
        if (owner == UINT32_MAX) {
            if (state->branchesJob == job) state->branchesJob = NULL;
            P_JobRelease(job);
            continue;
        }
        Prog_UsePanel(state, owner);
        if (input->kind == Prog_JobKind_Icons) {
            Prog__TakeIcons(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_Git) {
            if (state->gitJob == job) state->gitJob = NULL;
            const Prog_GitStatus *status = job->result;
            if (status && StrIsEqual(input->path, state->directory.path)) {
                ArenaClear(&state->gitArena);
                state->git = (Prog_GitStatus){ .branch = StrCopy(&state->gitArena, status->branch), .root = StrCopy(&state->gitArena, status->root),
                                               .folder = StrCopy(&state->gitArena, input->path), .ahead = status->ahead, .behind = status->behind, .pullable = status->pullable,
                                               .changes = status->changes };
                MemCopy(state->git.counts, status->counts, sizeof(state->git.counts));
                for (u64 i = 0; i < status->marks.header.count; ++i) {
                    MapsPut(&state->gitArena, state->git.marks, StrCopy(&state->gitArena, status->marks.v[i].key), status->marks.v[i].value);
                }
                // A branch without an upstream has no commits to pull to count.
                if (status->behind >= 0) Prog_FetchGit(state, status->root);
                // The repository is watched, its whole tree where the system can and its .git folder, so that a change anywhere in it, a
                // commit or a checkout asks for its status again.
                u64 watched = status->root.length ? MapHashBytes(status->root.value, status->root.length) : 0;
                if (watched != state->gitWatched) {
                    P_DirectoryWatchStop(&state->gitWatch);
                    P_DirectoryWatchStop(&state->gitDirWatch);
                    state->gitWatched = watched;
                    if (watched) {
                        P_DirectoryWatchStartTree(&state->gitWatch, status->root, state->wake, state->wakeUser);
                        P_DirectoryWatchStart(&state->gitDirWatch, Prog_JoinPath(&state->frameArena, status->root, S(".git")), state->wake, state->wakeUser);
                    }
                }
                changed = true;
            }
            if (state->gitAgain) Prog_RequestGitStatus(state, state->directory.path);
        } else if (input->kind == Prog_JobKind_GitFetch) {
            // Seen to after the loop, as a pull is; named here so that it is not taken for a listing below.
        } else if (input->kind == Prog_JobKind_GitBranches) {
            if (state->branchesJob == job) {
                state->branchesJob = NULL;
                const ArrayStr *found = job->result;
                ArenaClear(&state->branchesArena);
                state->branches = (ArrayStr){0};
                for (u64 i = 0; found && i < found->header.count; ++i) ArrayPush(&state->branchesArena, state->branches, StrCopy(&state->branchesArena, found->v[i]));
                // The highlight starts on the branch checked out.
                for (u64 i = 0; i < state->branches.header.count; ++i) if (StrIsEqual(state->branches.v[i], state->git.branch)) state->branchesHighlight = (u32)i;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_GitPull) {
            const P_FileError *error = job->result;
            if (error && error->code) Prog_Notify(state, Prog_NoticeKind_Error, S("pull.failed"), Tr("Couldn't pull"), error->message);
            if (!error || !error->code) Prog_Reload(state);
            changed = true;
        } else if (input->kind == Prog_JobKind_GitSwitch) {
            const P_FileError *error = job->result;
            // Refused, nothing changed, and its message stays in the status bar, which a listing would clear; else the files change with
            // the branch, and the branch and its changes are asked again.
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("switch.failed"), StrFormat(&state->frameArena, TrF("Couldn't switch to \"%S\""), input->name), error->message);
            } else {
                Prog_RequestGitStatus(state, state->directory.path);
                Prog_Reload(state);
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_SidebarTree) {
            // A listing that failed leaves the subfolders found before.
            u32 node = Prog_TreeNodeOf(state, input->path, false);
            if (state->treeListings) --state->treeListings;
            if (node != UINT32_MAX) {
                state->treeNodes.v[node].listing = false;
                if (job->result) Prog_TreeTake(state, input->path, input->names, input->rows, input->rowCount);
                if (state->treeNodes.v[node].again) {
                    state->treeNodes.v[node].again = false;
                    Prog_TreeList(state, node);
                }
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_RecentsCheck) {
            if (state->recentsCheckJob == job) state->recentsCheckJob = NULL;
            // The recents left out by path, as they may have changed since the check started.
            if (input->rowCount) {
                Scratch scratch = GetScratch();
                u64 count = state->recents.header.count, kept = 0;
                String *paths = ArenaPushArray(scratch.arena, Max(count, (u64)1), String);
                Prog_RecentRank *ranks = ArenaPushArray(scratch.arena, Max(count, (u64)1), Prog_RecentRank);
                for (u64 i = 0; i < count; ++i) {
                    b32 gone = false;
                    for (u64 g = 0; g < input->rowCount && !gone; ++g) gone = StrIsEqual(state->recents.v[i], input->names[g]);
                    if (gone) continue;
                    paths[kept] = state->recents.v[i];
                    ranks[kept++] = state->recentRanks[i];
                }
                if (kept < count) {
                    Prog_SetRecents(state, paths, ranks, kept);
                    if (state->storeRecents == Prog_StoreRecents_Persistent) Prog_SaveList(state, Prog_RecentsFile, state->recents);
                    changed = true;
                }
                ReleaseScratch(scratch);
            }
            if (state->recentsCheckAgain) Prog_CheckRecents(state);
        } else if (input->kind == Prog_JobKind_Repos) {
            const Prog_Repos *found = job->result;
            if (state->reposJob == job) {
                state->reposJob = NULL;
                for (u64 i = 0; found && StrIsEqual(input->path, state->directory.path) && i < found->header.count; ++i) {
                    Prog_Repo repo = found->v[i].value, *known = MapsGetPtrNull(state->repos, found->v[i].key);
                    if (known) {
                        // A status asked again that failed or timed out keeps the counts it had.
                        b32 kept = input->offset && repo.behind < 0 && known->behind >= 0;
                        known->changes = input->offset && repo.changes < 0 ? Max(known->changes, 0) : repo.changes;
                        known->ahead = kept ? known->ahead : repo.ahead;
                        known->behind = kept ? known->behind : repo.behind;
                    } else {
                        MapsPut(&state->repoArena, state->repos, StrCopy(&state->repoArena, found->v[i].key), ((Prog_Repo){ .branch = StrCopy(&state->repoArena, repo.branch), .changes = -1, .ahead = -1, .behind = -1 }));
                    }
                    changed = true;
                }
                // A status that failed or timed out counts as nothing to show, and the next one goes on.
                // The repository it asked about by name, as a fetch done meanwhile can have sent reposNext back to another.
                Prog_Repo *asked = input->offset && input->rowCount && StrIsEqual(input->path, state->directory.path) ? MapsGetPtrNull(state->repos, input->names[0]) : NULL;
                if (asked && asked->changes < 0) asked->changes = 0;
                Prog_NextRepoStatus(state);
                Prog_NextRepoFetch(state);
            }
        } else if (input->kind == Prog_JobKind_Open) {
            P_FileError *error = job->result;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("open.failed"), StrFormat(&state->frameArena, TrF("Couldn't open \"%S\""), Prog_FolderName(input->path)), error->message);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Rename) {
            P_FileError *error = job->result;
            changed = true;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("rename.failed"), StrFormat(&state->frameArena, TrF("Couldn't rename \"%S\" to \"%S\""), input->name, input->newName), error->message);
            } else {
                String from = Prog_JoinPath(&state->frameArena, input->path, input->name), to = Prog_JoinPath(&state->frameArena, input->path, input->newName);
                Prog_PushUndo(state, Prog_UndoKind_Rename, &from, &to, 1);
                Prog_FollowMoved(state, &from, &to, 1);
                Prog_IndexRefresh(state, input->path);
                Prog_TreeChanged(state, input->path);
                Prog_ServerListsChanged(state, input->path, false);
                state->placesTime = 0;
                // The folder shown, renamed from the sidebar, goes on showing under its new name.
                if (Prog_IsUnder(state->directory.path, from)) {
                    String shown = StrFormat(&state->frameArena, "%S%S", to, StrFrom(state->directory.path, from.length));
                    if (state->historyAt < state->history.header.count) state->history.v[state->historyAt] = StrCopy(&state->historyArena, shown);
                    Prog_RequestDirectory(state, shown, false, state->historyAt);
                }
                // Reloading now, rather than on the watch, selects the new name without waiting.
                String listed = input->prefix.length ? StrFormat(&state->frameArena, "%S/%S", input->prefix, input->newName) : input->newName;
                String folder = input->prefix.length ? Prog_JoinPath(&state->frameArena, state->directory.path, input->prefix) : state->directory.path;
                // While the next item is being renamed, the selection stays with it.
                if (StrIsEqual(folder, input->path) && state->renaming) Prog_Reload(state);
                else if (StrIsEqual(folder, input->path) && Prog_SelectNext(state, listed)) {
                    Prog_Reload(state);
                }
            }
        } else if (input->kind == Prog_JobKind_Transfer || input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete || input->kind == Prog_JobKind_Create ||
                   input->kind == Prog_JobKind_Link || input->kind == Prog_JobKind_EmptyTrash || input->kind == Prog_JobKind_Restore || input->kind == Prog_JobKind_BinWait) {
            changed = true;
            // The bin's listing has no watcher to see it emptied, and its icon shows whether it holds anything.
            b32 binChanged = input->kind == Prog_JobKind_EmptyTrash || input->kind == Prog_JobKind_Restore || input->kind == Prog_JobKind_BinWait;
            if (binChanged && P_IsTrashFolder(state->directory.path)) Prog_Reload(state);
            if (binChanged || input->kind == Prog_JobKind_Trash || (input->kind == Prog_JobKind_Delete && P_IsTrashFolder(input->path))) {
                Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
            }
            b32 created = input->kind == Prog_JobKind_Create || input->kind == Prog_JobKind_Link;
            // The drive index learns of the folders it changed: where the items went, and for a move or a delete where they were.
            Prog_IndexRefresh(state, input->path);
            Prog_TreeChanged(state, input->path);
            Prog_ServerListsChanged(state, input->path, false);
            if (input->move || input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete) {
                String last = input->path;
                for (u64 i = 0; i < input->pathCount; ++i) {
                    String parent = Prog_ParentPath(input->paths[i]);
                    if (!StrIsEqual(parent, last)) {
                        Prog_IndexRefresh(state, parent);
                        Prog_TreeChanged(state, parent);
                        Prog_ServerListsChanged(state, parent, false);
                    }
                    last = parent;
                }
            }
            P_FileError error = created ? (job->result ? ((Prog_Created *)job->result)->error : (P_FileError){0})
                              : job->result ? *(P_FileError *)job->result : (P_FileError){0};
            String verb = input->transferOp == Prog_TransferOp_ConvertAudio ? NoTr("Convert audio") : input->transferOp == Prog_TransferOp_AudioTags ? NoTr("Save tags") : input->transferOp == Prog_TransferOp_ExtractCover ? NoTr("Save cover") :
                          input->transferOp == Prog_TransferOp_CompressVideo ? NoTr("Compress video") : input->transferOp == Prog_TransferOp_Download || input->transferOp == Prog_TransferOp_Torrent || input->transferOp == Prog_TransferOp_TorrentFetch ? NoTr("Download") : input->kind == Prog_JobKind_Trash ? NoTr("Trash") : input->kind == Prog_JobKind_Delete || input->kind == Prog_JobKind_EmptyTrash ? NoTr("Delete") : input->kind == Prog_JobKind_Create ? NoTr("Create") : input->kind == Prog_JobKind_Link ? NoTr("Paste shortcut") :
                          input->kind == Prog_JobKind_Restore ? NoTr("Restore") : input->transferOp == Prog_TransferOp_Pack ? NoTr("Compress") :
                          input->transferOp == Prog_TransferOp_ExtractHere || input->transferOp == Prog_TransferOp_ExtractToFolder ? NoTr("Extract") : input->move ? NoTr("Move") : NoTr("Copy");
            // One stopped from its card, with Escape or in the system's own progress window ends without an error.
            if (error.code && !P_IsCancelled(&job->cancelToken) && !P_FileErrorIsCancel(error)) {
                String failed = input->transferOp == Prog_TransferOp_ConvertAudio ? Tr("Converting the audio failed") : input->transferOp == Prog_TransferOp_AudioTags ? Tr("Saving the tags failed") : input->transferOp == Prog_TransferOp_ExtractCover ? Tr("Saving the cover failed") :
                                input->transferOp == Prog_TransferOp_CompressVideo ? Tr("Compress video failed") : input->transferOp == Prog_TransferOp_Download || input->transferOp == Prog_TransferOp_Torrent || input->transferOp == Prog_TransferOp_TorrentFetch ? Tr("Download failed") : input->kind == Prog_JobKind_Trash ? Tr("Remove failed") : input->kind == Prog_JobKind_Delete || input->kind == Prog_JobKind_EmptyTrash ? Tr("Delete failed")
                              : input->kind == Prog_JobKind_Create ? Tr("Create failed") : input->kind == Prog_JobKind_Link ? Tr("Paste shortcut failed")
                              : input->kind == Prog_JobKind_Restore ? Tr("Restore failed") : input->transferOp == Prog_TransferOp_Pack ? Tr("Compress failed")
                              : input->transferOp == Prog_TransferOp_ExtractHere || input->transferOp == Prog_TransferOp_ExtractToFolder ? Tr("Extract failed")
                              : input->move ? Tr("Move failed") : Tr("Copy failed");
                // A trash or delete that fails leaves the files as they were, which is no harm done.
                b32 harmless = input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete || input->kind == Prog_JobKind_EmptyTrash;
                Prog_Notify(state, harmless ? Prog_NoticeKind_Warning : Prog_NoticeKind_Error, Prog_NoticeKey(&state->frameArena, verb), failed, error.message);
            } else if (created) {
                // The new item is selected once the listing shows it, and a new file or folder renamed.
                String name = Prog_ListedName(&state->frameArena, state, input->path, ((Prog_Created *)job->result)->name);
                if (name.length && Prog_SelectNext(state, name)) state->selectRename = input->kind == Prog_JobKind_Create;
            }
            if (!error.code && input->transferOp == Prog_TransferOp_CompressVideo && job->result && ((const Prog_Transferred *)job->result)->sizeBefore) {
                const Prog_Transferred *compressed = job->result;
                u32 percent = (u32)((compressed->sizeAfter * 100 + compressed->sizeBefore / 2) / compressed->sizeBefore);
                Prog_Notify(state, Prog_NoticeKind_Info, S("video.compressed"), Tr("Compressed"),
                            StrFormat(&state->frameArena, TrF("%S became %S, %u%% of the size."), Prog_FormatSize(&state->frameArena, compressed->sizeBefore),
                                      Prog_FormatSize(&state->frameArena, compressed->sizeAfter), percent));
            }
            // An audio file whose tags changed shows them where it shows, as its listing's own changes leave the inspector be; one whose cover
            // changed, or that failed, is read again.
            if (input->transferOp == Prog_TransferOp_AudioTags) {
                state->bulkStale = true;
                ArrayStr changes = StrSplit(&state->frameArena, input->name, '\n');
                u32 current = state->currentPanel;
                for (u32 panel = 0; panel < state->panelCount; ++panel) {
                    Prog_UsePanel(state, panel);
                    for (u64 i = 0; i < input->pathCount; ++i) {
                        // A tab not shown that shows the file reads it again once shown.
                        for (u32 t = 0; t < state->tabCount && state->tabs; ++t) {
                            if (t != state->activeTab && StrIsEqual(state->tabs[t].previewPath, input->paths[i])) state->tabs[t].previewPath = (String){0};
                        }
                        if (!StrIsEqual(state->previewPath, input->paths[i])) continue;
                        // One being read meanwhile may have read it before it changed, so it is read again too.
                        Prog_JobInput *reading = state->previewJob ? state->previewJob->input : NULL;
                        if (reading && reading->again) {
                            P_RequestCancel(&state->previewJob->cancelToken);
                            state->previewJob = NULL;
                            state->previewStamp = 0;
                        }
                        if (error.code || !input->name.length || state->previewJob) {
                            state->previewPath = (String){0};
                            continue;
                        }
                        for (u64 c = 0; c < changes.header.count; ++c) {
                            Index tab = StrIndexChar(changes.v[c], '\t', SSF_None);
                            for (u32 t = 0; tab.exists && t < Prog_AudioTagCount; ++t) {
                                if (StrIsEqual(StrFromTo(changes.v[c], 0, (i64)tab.value), Prog_AudioTagKeys[t])) state->previewTags.values[t] = StrCopy(&state->previewArena, StrFrom(changes.v[c], tab.value + 1));
                            }
                        }
                    }
                }
                Prog_UsePanel(state, current);
            }
            // A torrent's files are read once more when its download is over, to show what it left.
            if (input->transferOp == Prog_TransferOp_Torrent && StrIsEqual(state->previewPath, input->paths[0])) state->torrentRead = false;
            // One downloaded whole goes to the bin when the settings say so, as nothing more comes from it; the bin gives it back.
            if (input->transferOp == Prog_TransferOp_Torrent && !error.code && !P_IsCancelled(&job->cancelToken) && state->deleteFinishedTorrents &&
                Prog_TorrentWhole(input->paths[0], input->name)) {
                Prog_FileJobOp(state, Prog_JobKind_Trash, input->paths, 1, Prog_ParentPath(input->paths[0]), false, (String){0}, Prog_TransferOp_None);
            }
            // Copies, moves and new items that went through can be undone.
            if (!error.code && input->kind == Prog_JobKind_Transfer && job->result) {
                const Prog_Transferred *result = job->result;
                // A new archive is selected and renamed once the listing shows it, as a new folder is, its name before .zip ready to be typed over.
                String packed = input->transferOp == Prog_TransferOp_Pack && result->placed.header.count == 1 ? Prog_EntryLeaf(result->placed.v[0]) : (String){0};
                if (packed.length) packed = Prog_ListedName(&state->frameArena, state, input->path, packed);
                // The first item placed, past any merged into one already there, which has no place of its own.
                u64 shown = 0;
                while (shown < result->placed.header.count && !result->placed.v[shown].length) ++shown;
                if (packed.length && Prog_SelectNext(state, packed)) {
                    state->selectRename = true;
                } else if (shown < result->placed.header.count && Prog_ListedName(&state->frameArena, state, input->path, Prog_FolderName(result->placed.v[shown])).length &&
                           !Prog_WentOn(state, &state->frameArena, input->focusedAtStart)) {
                    // Not while the user has gone on to another item since it started, which they keep.
                    // What was pasted into the folder shown is selected once its listing shows it, all of it; a torrent fetched for its
                    // files to be chosen shows them in the inspector.
                    if (input->transferOp == Prog_TransferOp_TorrentFetch) state->previewShown = true;
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < result->placed.header.count; ++i) {
                        if (!result->placed.v[i].length) continue;
                        String name = Prog_ListedName(&state->frameArena, state, input->path, Prog_FolderName(result->placed.v[i]));
                        ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, name));
                    }
                }
                if (result->placed.header.count == input->pathCount) {
                    Prog_PushUndo(state, input->move ? Prog_UndoKind_Move : Prog_UndoKind_Copy, input->move ? input->paths : NULL, result->placed.v, input->pathCount);
                    if (input->move) Prog_FollowMoved(state, input->paths, result->placed.v, input->pathCount);
                }
            }
            // Items sent to the bin can be taken back out.
            if (!error.code && input->kind == Prog_JobKind_Trash) Prog_PushUndo(state, Prog_UndoKind_Trash, NULL, input->paths, input->pathCount);
            // What is gone leaves the disk usage shown, which keeps the rest as it was scanned; the folder it was in is chosen in its place.
            if (!error.code && (input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete)) {
                for (u64 i = 0; i < input->pathCount; ++i) {
                    u32 left = Prog_UsageRemove(&state->usage, input->paths[i]);
                    if (left == UINT32_MAX) continue;
                    state->usageSelected = left;
                    state->usageFile = state->usageHover = UINT32_MAX;
                    state->usageCellsFor = (R_Rect){0};
                }
            }
            if (!error.code && input->kind == Prog_JobKind_Create && job->result) {
                String created = Prog_JoinPath(&state->frameArena, input->path, ((Prog_Created *)job->result)->name);
                Prog_PushUndo(state, Prog_UndoKind_Create, NULL, &created, 1);
            }
            // Reloading now shows the result without waiting for the watch, and the places, one of whose folders may be gone, are listed again.
            if (!error.code) Prog_Reload(state);
            state->placesTime = 0;
        } else if (input->kind == Prog_JobKind_Undo) {
            P_FileError *error = job->result;
            changed = true;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, input->redo ? S("redo.failed") : S("undo.failed"), input->redo ? Tr("Redo failed") : Tr("Undo failed"), error->message);
                // What came out of a bin before another failed can still go back in; the job kept only those.
                const Prog_Undo *done = &input->undo;
                b32 restored = done->kind == Prog_UndoKind_Trash ? !input->redo : (done->kind == Prog_UndoKind_Create || done->kind == Prog_UndoKind_Copy) && input->redo;
                if (restored && done->count) Prog_PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, NULL, done->to, done->count);
            } else if (input->undo.kind == Prog_UndoKind_Trash) {
                // Back out of the bin, or into it again, which the other stack then reverses; what came back is selected where it shows.
                const Prog_Undo *done = &input->undo;
                Prog_PushReversed(state, input->redo, overtaken, overtakenAt, Prog_UndoKind_Trash, NULL, done->to, done->count);
                Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
                if (!input->redo) {
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < done->count; ++i) {
                        if (Prog_SamePath(Prog_ParentPath(done->to[i]), state->directory.path)) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, Prog_EntryLeaf(done->to[i])));
                    }
                }
            } else if (input->undo.kind == Prog_UndoKind_Create || input->undo.kind == Prog_UndoKind_Copy) {
                // New items and copies went to the bin, or came back out of it, which the other stack then reverses; what came back is selected where it shows.
                const Prog_Undo *done = &input->undo;
                Prog_PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, NULL, done->to, done->count);
                Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
                if (input->redo) {
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < done->count; ++i) {
                        if (Prog_SamePath(Prog_ParentPath(done->to[i]), state->directory.path)) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, Prog_EntryLeaf(done->to[i])));
                    }
                }
            } else if (input->undo.kind == Prog_UndoKind_Rename || input->undo.kind == Prog_UndoKind_Move) {
                // The items are back at `from`, so the way back to `to` is the same step the other way round.
                const Prog_Undo *done = &input->undo;
                Prog_FollowMoved(state, done->to, done->from, done->count);
                Prog_PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, done->to, done->from, done->count);
            }
            for (u64 i = 0; i < input->undo.count; ++i) {
                if (input->undo.from) Prog_ServerListsChanged(state, Prog_ParentPath(input->undo.from[i]), false);
                if (input->undo.to) Prog_ServerListsChanged(state, Prog_ParentPath(input->undo.to[i]), false);
            }
            Prog_Reload(state);
            // The presses that came while it ran go on, a step each, unless this one failed.
            if (moreUndo && !(error && error->code)) {
                Prog_ReverseLast(state, state->undoMoreRedo);
                state->undoMore = state->undoJob ? moreUndo - 1 : 0;
            }
        } else if (input->kind == Prog_JobKind_Index) {
            if (state->indexJob == job) state->indexJob = NULL;
            const Prog_Indexed *result = job->result;
            if (result && !P_IsCancelled(&job->cancelToken)) {
                Prog_Index *index = &state->index;
                // Past the folders listed, and the files between them.
                state->indexAt = result->listed < input->pathCount ? input->entries[result->listed] : input->entries[input->pathCount - 1] + (u64)1;
                for (u64 i = 0; i < result->count; ++i) Prog_IndexAdd(index, result->names[i], result->parents[i], (u8)result->flags[i]);
                // Another frame hands out the next slice.
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_IndexRefresh) {
            const P_DirectoryResult *listing = job->result;
            if (listing && !listing->cancelled && state->indexDone && !P_IsCancelled(&job->cancelToken)) {
                u32 folder = Prog_IndexFind(&state->index, input->path);
                if (folder != UINT32_MAX) Prog_IndexApply(&state->index, folder, listing->files.v, listing->files.header.count);
            }
        } else if (input->kind == Prog_JobKind_IndexFinish) {
            state->indexSaved = job->result && *(const b32 *)job->result;
        } else if (input->kind == Prog_JobKind_IndexLoad) {
            if (state->indexLoadJob == job) state->indexLoadJob = NULL;
            const Prog_Indexed *result = job->result;
            b32 usable = result && result->count && !state->indexDone && !P_IsCancelled(&job->cancelToken);
            if (usable && result->fresh && result->whole.count) {
                // A recent one is the index, with no walk. Its names are in the file read, in the job's arena.
                Prog_IndexRelease(&state->index);
                state->index = result->whole;
                state->index.arena = job->arena;
                job->arena = (Arena){0};
                state->indexDone = state->indexSaved = state->indexKnown = true;
                // The folders that changed since the file was written.
                for (u64 i = 0; i < state->indexTouched.header.count; ++i) Prog_IndexRefresh(state, state->indexTouched.v[i]);
                changed = true;
            } else {
                if (result) {
                    Prog_Index unused = result->whole;
                    Prog_IndexRelease(&unused);
                }
                // Another is searched while the walk runs, kept in the job's arena, where its names point into the file read.
                if (usable) {
                    Prog_Index *saved = &state->savedIndex;
                    Prog_IndexRelease(saved);
                    *saved = (Prog_Index){ .arena = job->arena, .names = result->packed, .parents = result->parents, .flags = (u8 *)result->flags, .count = result->count };
                    job->arena = (Arena){0};
                    changed = true;
                }
            }
        } else if (input->kind == Prog_JobKind_GoTo) {
            if (state->gotoJob == job) state->gotoJob = NULL;
            String wanted = StrMake((const char *)state->gotoFolder, state->gotoFolderLength);
            if (job->result && StrIsEqual(input->path, wanted) && !P_IsCancelled(&job->cancelToken)) {
                ArenaRelease(&state->gotoArena);
                state->gotoArena = job->arena;
                job->arena = (Arena){0};
                state->gotoListing = *(Prog_GoToListed *)job->result;
                state->gotoListed = true;
                state->gotoRows = NULL;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Mount) {
            Prog_ServerReplied(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_SshHosts) {
            if (state->sshJob == job) state->sshJob = NULL;
            if (job->result) {
                ArenaRelease(&state->sshArena);
                state->sshArena = job->arena;
                job->arena = (Arena){0};
                state->sshHosts = *(Prog_SshHosts *)job->result;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_ServerOpen) {
            Prog_ServerFileOpened(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_ServerSave) {
            Prog_ServerFileSaved(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_PickKey) {
            if (state->serverKeyJob == job) state->serverKeyJob = NULL;
            const String *picked = job->result;
            if (picked && picked->length) Prog_ServerKeyPicked(state, *picked);
            changed = true;
        } else if (input->kind == Prog_JobKind_Reveal) {
            if (job->result && input->generation == state->generation) Prog_ShowInFolder(state, *(String *)job->result, input->inTab);
            changed = true;
        } else if (input->kind == Prog_JobKind_Fonts) {
            if (state->fontsJob == job) state->fontsJob = NULL;
            if (job->result && !P_IsCancelled(&job->cancelToken)) {
                ArenaRelease(&state->fontsArena);
                state->fontsArena = job->arena;
                job->arena = (Arena){0};
                const Prog_FontsListed *listed = job->result;
                state->fontNames = listed->names;
                state->fontCount = listed->count;
                // The picker, open meanwhile, goes to the family the option has.
                if (state->paletteOpen && state->paletteMode == Prog_PaletteMode_Fonts && !state->palette.length) Prog_OpenFontPicker(state, (Prog_Option)state->fontOption);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_FilesList && input->miller) {
            for (u32 i = 0; state->millerColumns && i < Prog_MillerSlots; ++i) {
                Prog_MillerColumn *column = &state->millerColumns->v[i];
                if (column->job != job) continue;
                column->job = NULL;
                if (!job->result || P_IsCancelled(&job->cancelToken)) continue;
                ArenaRelease(&column->arena);
                column->arena = job->arena;
                job->arena = (Arena){0};
                const Prog_FilesListed *listed = job->result;
                column->items = listed->items;
                column->count = listed->count;
                column->listed = true;
                column->listedAt = PlatformNowMicroseconds();
                if (!column->watch.native) P_DirectoryWatchStart(&column->watch, column->path, state->wake, state->wakeUser);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_FilesList) {
            if (state->filesJob == job) state->filesJob = NULL;
            if (job->result && state->filesOpen && StrIsEqual(input->path, state->filesFolder) && !P_IsCancelled(&job->cancelToken)) {
                ArenaRelease(&state->filesListArena);
                state->filesListArena = job->arena;
                job->arena = (Arena){0};
                const Prog_FilesListed *listed = job->result;
                state->filesItems = listed->items;
                state->filesCount = listed->count;
                state->filesListed = true;
                state->filesWidest = 0;
                // The folder the path goes on into is lit, until something is typed.
                for (u64 i = 0; state->filesChild.length && !Prog_EditText(&state->filesSearch).length && i < listed->count; ++i) {
                    if (StrIsEqual(listed->items[i].file.name, state->filesChild)) {
                        state->filesHighlight = (u32)i;
                        state->filesLit = state->filesReveal = true;
                    }
                }
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Places) {
            if (state->placesJob == job) state->placesJob = NULL;
            // The first listing left the devices out, for the window to open without them; they are asked for now.
            if (input->opening) state->placesTime = 0;
            state->devicesRemembered = input->opening;
            if (job->result) state->devicesHash = ((Prog_Places *)job->result)->devicesHash;
            if (job->result) {
                Prog_Places *result = job->result;
                Prog_LeaveLostDrives(state, state->drives, result->drives);
                Prog_RelistDrives(state, state->drives, result->drives);
                // A busy drive keeps the name it last had, which it may give only once it answers.
                for (u64 i = 0; i < result->drives.header.count; ++i) {
                    P_Place *drive = &result->drives.v[i];
                    const P_Place *known = drive->busy ? Prog_PathDrive(state, drive->path) : NULL;
                    if (known && StrIsEqual(known->path, drive->path)) drive->name = StrCopy(&job->arena, known->name);
                }
                ArenaRelease(&state->placesArena);
                state->placesArena = job->arena;
                job->arena = (Arena){0};
                // This PC leads the places, and the Network follows it.
                state->places = (P_ArrayPlace){0};
                ArrayPush(&state->placesArena, state->places, ((P_Place){ .name = Prog_ThisPC, .path = Prog_ThisPC }));
                if (P_NetworkFolder().length) ArrayPush(&state->placesArena, state->places, ((P_Place){ .name = P_NetworkFolder(), .path = P_NetworkFolder() }));
                if (result->cloudsRead) {
                    ArenaClear(&state->cloudArena);
                    state->clouds = (P_ArrayPlace){0};
                    for (u64 i = 0; i < result->clouds.header.count; ++i) {
                        P_Place place = result->clouds.v[i];
                        place.name = StrCopy(&state->cloudArena, place.name), place.path = StrCopy(&state->cloudArena, place.path);
                        ArrayPush(&state->cloudArena, state->clouds, place);
                    }
                }
                // The cloud drives' folders follow the home folder, as in Explorer, but for those among the places already.
                for (u64 i = 0; i < result->places.header.count; ++i) {
                    ArrayPush(&state->placesArena, state->places, result->places.v[i]);
                    for (u64 c = 0; result->places.v[i].home && c < state->clouds.header.count; ++c) {
                        b32 known = false;
                        for (u64 k = 0; k < result->places.header.count && !known; ++k) known = Prog_EqualFolded(result->places.v[k].path, state->clouds.v[c].path);
                        if (!known) ArrayPush(&state->placesArena, state->places, state->clouds.v[c]);
                    }
                }
                // Explorer's pinned folders, which the bookmarks show after their own.
                if (result->pinnedRead) {
                    ArenaClear(&state->pinnedArena);
                    state->pinned = (P_ArrayPlace){0};
                    for (u64 i = 0; i < result->pinned.header.count; ++i) {
                        P_Place place = result->pinned.v[i];
                        place.name = StrCopy(&state->pinnedArena, place.name), place.path = StrCopy(&state->pinnedArena, place.path);
                        ArrayPush(&state->pinnedArena, state->pinned, place);
                    }
                }
                Prog_OrderPlaces(state);
                Prog_OrderDrives(state, &result->drives);
                state->drives = result->drives;
                state->pathRoots = result->roots;
                for (u64 c = 0; c < state->clouds.header.count; ++c) ArrayPush(&state->placesArena, state->pathRoots, state->clouds.v[c].path);
                state->searchPlaces = result->searched;
                state->missingBookmarks = result->missing;
                Prog_RequestShares(state);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_UpdateCheck) {
            if (state->updateJob == job) state->updateJob = NULL;
            Prog_LatestRelease *release = job->result;
            b32 manual = state->updateManual;
            state->updateManual = false;
            if (release && release->fetched) {
                // What the job kept, now here: the release while it is newer, and the version offered last.
                b32 newer = Prog_VersionNewer(release->version, S(LANTERN_VERSION));
                String shown = StrCopy(&state->frameArena, release->notify ? release->version : state->updateShown);
                ArenaClear(&state->updateArena);
                state->updateShown = StrCopy(&state->updateArena, shown);
                state->update = !newer ? (Prog_LatestRelease){0} : (Prog_LatestRelease){ StrCopy(&state->updateArena, release->version), StrCopy(&state->updateArena, release->page),
                                                                              StrCopy(&state->updateArena, release->asset), true, false };
                if (newer && (release->notify || manual)) {
                    b32 own = release->asset.length != 0;
                    Prog_NotifyAction(state, Prog_NoticeKind_Info, S("update.available"), StrFormat(&state->frameArena, TrF("Lantern %S is out"), release->version),
                                      own ? Tr("Update downloads it and starts Lantern again in it, with the panels and tabs as they are.") : Tr("Its page has the downloads."),
                                      Prog_CommandKind_UpdateInstall, own ? Tr("Update") : Tr("Open Page"));
                } else if (manual && !newer) {
                    Prog_Notify(state, Prog_NoticeKind_Info, S("update.none"), Tr("Lantern is up to date"), StrFormat(&state->frameArena, TrF("%S is the latest version."), S(LANTERN_VERSION)));
                }
            } else if (manual) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't check for updates"), Tr("GitHub did not answer, or curl is missing."));
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_UpdateInstall) {
            if (state->updateJob == job) state->updateJob = NULL;
            state->updateInstalling = false;
            P_FileError *error = job->result;
            if (error && !error->code) {
                state->updateExecutable = StrCopy(&state->updateArena, input->path);
                state->updateReady = true;
            } else {
                Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't update Lantern"), error ? Prog_Tr(error->message) : (String){0});
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_Shares) {
            if (state->sharesJob == job) state->sharesJob = NULL;
            if (job->result && !P_IsCancelled(&job->cancelToken)) {
                ArenaRelease(&state->sharesArena);
                state->sharesArena = job->arena;
                job->arena = (Arena){0};
                state->shares = *(P_ArrayPlace *)job->result;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Save) {
            P_FileError *error = job->result;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog_FolderName(input->path)), error->message);
                changed = true;
            }
            u32 slot = Prog__SaveSlot(Prog_EntryLeaf(input->path));
            P_Job *next = state->saveNext[slot];
            state->saveNext[slot] = NULL;
            state->saving[slot] = next != NULL;
            if (next) P_JobSubmit(next);
        } else if (input->kind == Prog_JobKind_LongPaths) {
            state->longPaths = P_LongPathsEnabled();
            state->longPathsSetting = false;
        } else if (input->kind == Prog_JobKind_ArchivePassword) {
            // A password that opens it is kept for the archive, and what failed for the want of it is tried again; a wrong one is selected
            // to type over.
            const b32 *opens = job->result;
            if (state->passwordArchive.length && StrIsEqual(input->path, state->passwordArchive)) {
                state->passwordTrying = false;
                if (opens && *opens) {
                    P_ArchiveSetPassword(input->path, input->name);
                    Prog_ClosePassword(state);
                    Prog_Reload(state);
                    // Other panels in the archive list it again too, as the inspector's list of it, whose names may have been encrypted.
                    u32 back = state->currentPanel;
                    for (u32 p = 0; p < state->panelCount; ++p) {
                        Prog_UsePanel(state, p);
                        // An inspector showing it reads it again, for its counts.
                        if (StrIsEqual(state->previewPath, input->path)) state->previewPath = (String){0};
                        if (p == back) continue;
                        String shown = state->directory.path;
                        if (shown.length >= input->path.length && StrIsEqual(StrFromTo(shown, 0, (i64)input->path.length), input->path) &&
                            (shown.length == input->path.length || shown.value[input->path.length] == '/')) {
                            Prog_Reload(state);
                        }
                    }
                    Prog_UsePanel(state, back);
                } else {
                    state->passwordWrong = true;
                    state->password.anchor = 0;
                    state->password.cursor = state->password.length;
                }
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Programs) {
            const b8 *found = job->result;
            if (found) state->hasFfmpeg = found[0], state->hasAria2Next = found[1], changed = true;
        } else if (input->kind == Prog_JobKind_TorrentProgress) {
            // For the torrent the inspector still shows: by its download under way, else whole where its files are there, of those ticked, as
            // an earlier choice may have left pieces of the others; unknown while none of them is.
            const Prog_TorrentProgress *result = job->result;
            u32 count = state->torrent.fileCount;
            if (result && StrIsEqual(input->name, state->previewPath) && count == input->pathCount && state->torrentSkip) {
                b32 any = result->under;
                for (u32 i = 0; !any && i < count; ++i) any = result->exists[i] && !state->torrent.files[i].pad;
                if (any && !state->torrentDone) state->torrentDone = ArenaPushArray(&state->previewArena, count, u64);
                for (u32 i = 0; any && i < count; ++i) {
                    state->torrentDone[i] = result->under ? result->done[i] : result->exists[i] && !state->torrentSkip[i] ? state->torrent.files[i].size : 0;
                }
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Measure) {
            Prog_Measured *result = job->result;
            if (state->measureJob == job) state->measureJob = NULL;
            b32 took = result && StrIsEqual(input->path, state->directory.path) && !P_IsCancelled(&job->cancelToken), refiltered = false;
            if (took) {
                // A refresh may have replaced the listing while the job ran.
                b32 sameListing = input->listing == state->listing;
                struct { MapHeader header; struct { String key; u64 value; } *v; } rows = {0};
                if (!sameListing) {
                    for (u64 i = 0; i < state->directory.count; ++i) MapsPut(&state->frameArena, rows, state->directory.entries[i].file.name, i + 1);
                }
                for (u64 i = 0; i < result->count; ++i) {
                    u64 row = sameListing ? input->rows[i] : MapsGet(rows, u64, input->names[i]) - 1;
                    if (row >= state->directory.count || state->directory.entries[row].file.kind != P_FileKind_Directory) continue;
                    Prog_Entry *entry = &state->directory.entries[row];
                    entry->measured = true;
                    entry->remeasure = false;
                    entry->folders = result->totals[i].folders;
                    entry->files = result->totals[i].files;
                    entry->bytes = result->totals[i].bytes;
                    // Kept for the next time the folder is shown.
                    if (state->sizes.header.count >= Prog_MaxCachedSizes) {
                        ArenaClear(&state->sizeArena);
                        state->sizes = (Prog_SizeMap){0};
                    }
                    String path = Prog_JoinPath(&state->frameArena, input->path, input->names[i]);
                    P_DirectoryTotals *known = MapsGetPtrNull(state->sizes, path);
                    if (known) *known = result->totals[i];
                    else MapsPut(&state->sizeArena, state->sizes, StrCopy(&state->sizeArena, path), result->totals[i]);
                }
                changed = true;
                refiltered = Prog_SortByTotals(state);
            }
            Prog_MeasureFolders(state);
            // Groups by the totals take the folders out of Unknown once all are measured, rather than moving rows at every batch, unless the sort just grouped them.
            if (took && !state->measureJob && !refiltered) Prog_RegroupByTotals(state);
        }
        P_JobRelease(job);
    }
    // Once a fetch or a pull is done, whether the panel it was for is still open or not, the panels in its repository ask their status again,
    // to show what came, and another panel's repository is fetched in turn, as none was while it went on.
    for (u32 panel = 0; (fetched || pulled) && panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        // A Git column's repository that was fetched or pulled has its status asked again.
        String done[] = { fetchedRoot, pulledRoot };
        b32 shows = Prog_ShowsGit(state);
        for (u32 d = 0; shows && d < CArrayCount(done); ++d) {
            String leaf = done[d].length ? Prog_EntryLeaf(done[d]) : (String){0};
            if (!leaf.length || !StrIsEqual(Prog_JoinPath(&state->frameArena, state->reposPath, leaf), done[d])) continue;
            for (u64 i = 0; i < state->repos.header.count; ++i) {
                if (!StrIsEqual(state->repos.v[i].key, leaf)) continue;
                state->repos.v[i].value.again = true;
                state->reposNext = Min(state->reposNext, i);
            }
        }
        if (shows) Prog_NextRepoStatus(state);
        if (!state->git.branch.length) continue;
        u64 root = MapHashBytes(state->git.root.value, state->git.root.length);
        if (root == fetched || root == pulled) Prog_RequestGitStatus(state, state->directory.path);
        else if (state->git.behind >= 0) Prog_FetchGit(state, state->git.root);
    }
    // The shown folders' own repositories go first; the Git columns' after, and as git.fetch is turned on.
    b32 turnedOn = state->gitFetch && !state->gitFetchWas;
    state->gitFetchWas = state->gitFetch;
    for (u32 panel = 0; turnedOn && panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        if (state->git.branch.length && state->git.behind >= 0) Prog_FetchGit(state, state->git.root);
        state->reposFetchNext = 0;
    }
    for (u32 panel = 0; (fetched || pulled || turnedOn) && panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        Prog_NextRepoFetch(state);
    }
    Prog_UsePanel(state, state->activePanel);
    Prog_PollTorrentProgress(state);
    // A video shown in the inspector plays by itself once its still and its details are in, and ffmpeg is known to be there.
    Prog_LookUpPrograms(state);
    Prog_AutoplayVideo(state);
    return changed;
}

// The fill of a box floating over the window, such as the palette: the background, or the menus' fill where a translucent theme leaves it clear,
// so that what is under the box does not show through.
// Asks for a frame at `at` without input, the earliest of those asked for in a frame.
function void Prog_WakeAt(Prog_State *state, u64 at)
{
    state->wakeAt = state->wakeAt ? Min(state->wakeAt, at) : at;
}
