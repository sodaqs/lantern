// The background jobs: what each kind does on its worker, and what becomes of its result on the main thread.

// Whether the start of a file reads as text: no NUL bytes, and nearly all of it UTF-8; the end may cut a character.
// The archives the inspector lists by their extension; the system is asked only for these, since it is slow to say no.
#define Prog_PreviewArchiveItems 50000

// Devices.conf in the cache folder: the phones and cameras of the last full listing, a line each of a name and a type, a tab apart, for the
// next run's window to open with, rather than have their rows come in a moment later and move those after them.
#define Prog_DevicesFile S("Devices.conf")

function void Prog__DirectoryJob(P_Job *job)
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
        Prog__IndexSlice slice = { .input = input, .cancel = &job->cancelToken, .until = PlatformNowMicroseconds() + UINT64_C(30000) };
        slice.listings = ArenaPushArray(&job->arena, Max(input->pathCount, (u64)1), P_DirectoryResult);
        u32 lanes = Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes));
        P_RunLanes(lanes, Prog__IndexLane, &slice);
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
                Prog__IndexAddPacked(&result->whole, entry + 5, parent, entry[4]);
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
        Prog__SshHostsJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerOpen) {
        Prog__ServerOpenJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerSave) {
        Prog__ServerSaveJob(job);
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
            if ((at && Prog__EqualFolded(names[at - 1], name)) || !name.length || name.value[0] == '@') continue;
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
        result->items = Prog__SortEntries(entries, sorted, kept, Prog_Sort_Name, false, Prog_FolderSort_First, &job->cancelToken);
        result->count = result->items ? kept : 0;
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Inspect) {
        Prog_Inspected *result = ArenaPushStruct(&job->arena, Prog_Inspected);
        result->created = P_FileCreatedTime(input->path);
        Prog_TreeTotals tree = {0};
        b32 finished = Prog_MeasureTrees(&input->path, 1, &tree, &job->cancelToken);
        result->totals = Prog_TreeTotalsTaken(&tree, finished);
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
            ProfileScope("TransferItems") *error = Prog__Transfer(&job->arena, input, &result->placed, &job->cancelToken);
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
                        if (!Prog__SamePath(Prog_JoinPath(&job->arena, item->original, item->name), undo->to[i])) continue;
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
        count += Prog__GitDistrust(&job->arena, input->path, true, fetching + count);
        fetching[count++] = S("fetch");
        fetching[count++] = S("--quiet");
        fetching[count++] = S("--no-auto-gc");
        fetching[count++] = S("--upload-pack=git-upload-pack");
        u32 quietCount = Prog__GitQuiet(&job->arena, input->path, true, quiet);
        P_RunCommandWith(&job->arena, input->path, fetching, count, quiet, quietCount, 120000, &said, true, &job->cancelToken);
        return;
    }
    // The repositories among `names`, with their branches, or with `offset` set how many tracked files each has changed: untracked ones
    // are left out, which keeps a status of a big repository quick.
    if (input->kind == Prog_JobKind_Repos) {
        Prog_Repos *result = ArenaPushStruct(&job->arena, Prog_Repos);
        for (u64 i = 0; i < input->rowCount && !P_IsCancelled(&job->cancelToken); ++i) {
            String folder = Prog_JoinPath(&job->arena, input->path, input->names[i]), head = {0};
            if (!Prog__ReadGitHead(&job->arena, folder, &head)) continue;
            Prog_Repo repo = { .branch = Prog_GitBranch(head), .changes = -1, .ahead = -1, .behind = -1 };
            String status[Prog_GitStatusMost], changes = {0};
            u32 statusCount = input->offset ? Prog__GitStatusCommand(&job->arena, folder, S("--untracked-files=no"), status) : 0;
            if (input->offset && P_RunCommand(&job->arena, folder, status, statusCount, 4000, &changes, false)) {
                Prog_GitStatus counted = {0};
                Prog_ReadGitChanges(&job->arena, folder, folder, changes, &counted);
                repo.changes = (i32)counted.changes;
            }
            String commits[] = { S("git"), S("rev-list"), S("--left-right"), S("--count"), S("HEAD...@{upstream}") }, counts = {0};
            u64 ahead = 0, behind = 0;
            if (input->offset && P_RunCommand(&job->arena, folder, commits, CArrayCount(commits), 3000, &counts, false) && Prog__TakeNumber(&counts, &ahead) &&
                Prog__TakeNumber(&counts, &behind)) {
                repo.ahead = (i32)Min(ahead, (u64)INT32_MAX);
                repo.behind = (i32)Min(behind, (u64)INT32_MAX);
            }
            MapsPut(&job->arena, *result, input->names[i], repo);
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Usage) {
        Prog_Usage *result = ArenaPushStruct(&job->arena, Prog_Usage);
        job->result = Prog_ScanUsage(&job->arena, input->path, &input->usage, &job->cancelToken, result) ? result : NULL;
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
        Prog__SortNames(&job->arena, input->names, input->rows, count);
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
        u32 quietCount = Prog__GitQuiet(&job->arena, input->path, pull, quiet);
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
    // A hex view's find: the first place from `offset` to the end, and from the start back to it, that holds the bytes `name`, read a page and
    // as much more as they are long at a time, so that one across two pages is found.
    if (input->kind == Prog_JobKind_HexFind) {
        u64 *found = ArenaPushStruct(&job->arena, u64);
        *found = UINT64_MAX;
        String copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken), path = copy.length ? copy : input->path, pattern = input->name;
        Scratch scratch = GetScratchEx(&job->arena);
        for (u32 pass = 0; pattern.length && pass < 2 && *found == UINT64_MAX && !P_IsCancelled(&job->cancelToken); ++pass) {
            u64 at = pass ? 0 : input->offset, end = pass ? Min(input->offset + pattern.length - 1, input->size) : input->size;
            while (at + pattern.length <= end && *found == UINT64_MAX && !P_IsCancelled(&job->cancelToken)) {
                ArenaMark mark = ArenaGetMark(scratch.arena);
                String chunk = {0};
                if (!P_ReadFileAt(scratch.arena, path, at, Prog_HexPageBytes + pattern.length - 1, &chunk) || chunk.length < pattern.length) break;
                Index hit = StrIndexStr(chunk, pattern, SSF_None);
                if (hit.exists && at + hit.value + pattern.length <= end) *found = at + hit.value;
                ArenaRestore(mark);
                at += Prog_HexPageBytes;
            }
        }
        ReleaseScratch(scratch);
        job->result = found;
        return;
    }
    if (input->kind == Prog_JobKind_HexPage) {
        String *bytes = ArenaPushStruct(&job->arena, String), copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken);
        if (!P_ReadFileAt(&job->arena, copy.length ? copy : input->path, input->offset, Prog_HexPageBytes, bytes)) *bytes = (String){0};
        job->result = bytes;
        return;
    }
    if (input->kind == Prog_JobKind_PdfPage) {
        P_Image *image = ArenaPushStruct(&job->arena, P_Image);
        String copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken);
        if (!P_LoadPdfPage(&job->arena, copy.length ? copy : input->path, (u32)input->offset, (i32)input->size, image)) *image = (P_Image){0};
        job->result = image;
        return;
    }
    // A window of a text file too big to hold: from the line starting at `offset`, as many whole lines as Prog_TextWindow holds.
    if (input->kind == Prog_JobKind_TextWindow) {
        Prog_Preview *result = ArenaPushStruct(&job->arena, Prog_Preview);
        String read = {0};
        if (P_ReadFileAt(&job->arena, input->path, input->offset, Prog_TextWindow, &read)) {
            result->text = Prog__WholeLines(read, input->offset + read.length >= input->size);
            result->syntax = (u8)Prog_SyntaxForPath(input->name);
            result->lineCount = Prog_TextLines(&job->arena, result->text, (Prog_Syntax)result->syntax, input->open, &result->lines, &result->lineStates);
        }
        job->result = result;
        return;
    }
    // A big text file's lines, counted in steps of Prog_TextStep: the first line starting in each, its number and the highlighter's state
    // there, read through once. A code file's lines are put together across the reads to be highlighted, up to a window's length.
    if (input->kind == Prog_JobKind_TextIndex) {
        Prog_TextIndex *index = ArenaPushStruct(&job->arena, Prog_TextIndex);
        Prog_Syntax syntax = Prog_SyntaxForPath(input->name);
        u64 steps = input->size / Prog_TextStep + 1;
        index->offsets = ArenaPushArray(&job->arena, steps, u64);
        index->numbers = ArenaPushArray(&job->arena, steps, u64);
        index->states = ArenaPushArray(&job->arena, steps, u8);
        Scratch scratch = GetScratchEx(&job->arena);
        Arena carryArena = {0};
        StrBuilder carry = {0};
        u64 at = 0, lineStart = 0, lines = 0, step = 0;
        u8 open = 0;
        b32 failed = false;
        while (at < input->size && !P_IsCancelled(&job->cancelToken)) {
            ArenaMark mark = ArenaGetMark(scratch.arena);
            String chunk = {0};
            if (!P_ReadFileAt(scratch.arena, input->path, at, Prog_TextStep, &chunk) || !chunk.length) {
                failed = true;
                break;
            }
            u64 from = 0;
            for (u64 i = 0; i <= chunk.length; ++i) {
                b32 end = i == chunk.length;
                if (!end && chunk.value[i] != '\n') continue;
                String piece = StrFromTo(chunk, from, (i64)i);
                // A line that goes on in the next read is kept to be put together.
                if (end) {
                    if (syntax && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                    break;
                }
                // A line ends here: the highlighter goes past it, and the next one starts.
                for (; step < steps && step * Prog_TextStep <= lineStart; ++step) {
                    index->offsets[step] = lineStart, index->numbers[step] = lines, index->states[step] = open;
                }
                if (syntax) {
                    if (carry.buffer.length && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                    open = Prog_SyntaxLine(syntax, carry.buffer.length ? carry.buffer : piece, open, NULL);
                    carry = (StrBuilder){0};
                    ArenaClear(&carryArena);
                }
                ++lines;
                lineStart = at + i + 1;
                from = i + 1;
            }
            at += chunk.length;
            ArenaRestore(mark);
        }
        if (lineStart < input->size) {
            for (; step < steps && step * Prog_TextStep <= lineStart; ++step) index->offsets[step] = lineStart, index->numbers[step] = lines, index->states[step] = open;
            ++lines;
        }
        index->count = step;
        index->lines = lines;
        index->done = !failed && !P_IsCancelled(&job->cancelToken);
        ArenaRelease(&carryArena);
        ReleaseScratch(scratch);
        job->result = index;
        return;
    }
    // A big text file's lines the filter `name` keeps, read through once with the highlighter's state at each, up to as much as a window holds.
    if (input->kind == Prog_JobKind_TextFind) {
        Prog_FoundLines *found = ArenaPushStruct(&job->arena, Prog_FoundLines);
        found->version = (u32)input->line;
        Prog_Syntax syntax = Prog_SyntaxForPath(input->name);
        String filter = input->newName;
        struct { ArrayHeader header; u32 *v; } starts = {0};
        struct { ArrayHeader header; u64 *v; } numbers = {0};
        struct { ArrayHeader header; u8 *v; } states = {0};
        StrBuilder text = {0};
        Scratch scratch = GetScratchEx(&job->arena);
        Arena carryArena = {0};
        StrBuilder carry = {0};
        u64 at = 0, lines = 0;
        u8 open = 0;
        b32 failed = false;
        while (at < input->size && !found->cut && !P_IsCancelled(&job->cancelToken)) {
            ArenaMark mark = ArenaGetMark(scratch.arena);
            String chunk = {0};
            if (!P_ReadFileAt(scratch.arena, input->path, at, Prog_TextStep, &chunk) || !chunk.length) {
                failed = true;
                break;
            }
            b32 last = at + chunk.length >= input->size;
            u64 from = 0;
            for (u64 i = 0; i <= chunk.length && !found->cut; ++i) {
                b32 end = i == chunk.length;
                if (!end && chunk.value[i] != '\n') continue;
                String piece = StrFromTo(chunk, from, (i64)(end ? i : i + 1));
                // A line that goes on in the next read is put together with it, up to a window's length.
                if (end && !last) {
                    if (carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                    break;
                }
                if (carry.buffer.length && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                String line = carry.buffer.length ? carry.buffer : piece;
                from = i + 1;
                if (!line.length) break;
                String bare = line;
                if (bare.length && bare.value[bare.length - 1] == '\n') --bare.length;
                if (bare.length && bare.value[bare.length - 1] == '\r') --bare.length;
                if (Prog_FilterMatch(bare, filter, NULL)) {
                    if (text.buffer.length + line.length + 1 >= Prog_TextWindow) {
                        found->cut = true;
                        break;
                    }
                    ArrayPush(&job->arena, starts, (u32)text.buffer.length);
                    ArrayPush(&job->arena, numbers, lines);
                    ArrayPush(&job->arena, states, open);
                    StrBuildStr(&job->arena, &text, line);
                    if (line.value[line.length - 1] != '\n') StrBuildChar(&job->arena, &text, '\n');
                }
                if (syntax) open = Prog_SyntaxLine(syntax, bare, open, NULL);
                carry = (StrBuilder){0};
                ArenaClear(&carryArena);
                ++lines;
                if (end) break;
            }
            at += chunk.length;
            ArenaRestore(mark);
        }
        ArrayPush(&job->arena, starts, (u32)text.buffer.length);
        found->text = text.buffer;
        found->lines = starts.v;
        found->numbers = numbers.v;
        found->states = syntax ? states.v : NULL;
        found->count = (u32)numbers.header.count;
        found->done = !failed && !P_IsCancelled(&job->cancelToken);
        ArenaRelease(&carryArena);
        ReleaseScratch(scratch);
        job->result = found;
        return;
    }
    if (input->kind == Prog_JobKind_BulkTags) {
        Prog_BulkTags *bulk = ArenaPushStruct(&job->arena, Prog_BulkTags);
        String *paths = input->paths;
        u64 count = input->folder ? Prog_FolderAudio(&job->arena, input->path, &job->cancelToken, &paths) : input->pathCount;
        if (count) Prog_ReadBulkTags(&job->arena, paths, count, &job->cancelToken, Prog_CoverSide, bulk);
        job->result = bulk;
        return;
    }
    if (input->kind == Prog_JobKind_Preview && input->draft) {
        Prog_Preview *result = ArenaPushStruct(&job->arena, Prog_Preview);
        P_Image image = {0};
        i32 width = 0, height = 0;
        if (!P_IsCancelled(&job->cancelToken) && P_LoadImageDraft(&job->arena, input->path, Prog_DraftSide, &image, &width, &height)) {
            // One of another shape, as a thumbnail turned upright of a photo saved on its side, would jump as the picture comes.
            i64 apart = (i64)image.width * height - (i64)image.height * width;
            if ((apart < 0 ? -apart : apart) <= Max(width, height)) {
                *result = (Prog_Preview){ .pixels = image.pixels, .width = image.width, .height = image.height, .sourceWidth = width, .sourceHeight = height, .image = true };
            }
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_Preview) {
        // A 3D model's picture, else text where the start of the file reads as text, else the system's picture of it.
        // With the inspector set to hex, every file's bytes.
        Prog_Preview *result = ArenaPushStruct(&job->arena, Prog_Preview);
        // A file inside an archive is read from its copy taken out, but for one too large to be worth it, and one on a server from its copy
        // brought down, but for one too large to be without asking, unless it is there already.
        String copy = {0};
        if (!input->folder && P_IsServerPath(input->path)) {
            b32 fetch = input->whole || input->size <= Prog_ServerPreviewBytes;
            result->copy = copy = Prog_ServerCopy(&job->arena, input->path, fetch, input->progress, &job->cancelToken);
            result->offered = !copy.length && !fetch;
            // One that is not here shows as its type's icon beside its details, rather than what reading it would find.
            if (!copy.length) {
                P_Image icon = {0};
                Scratch scratch = GetScratchEx(&job->arena);
                if (P_LoadFileThumbnail(scratch.arena, input->path, P_FileKind_File, Prog_PreviewSize, false, &job->cancelToken, &icon)) {
                    result->pixels = Prog_ResizeIcon(&job->arena, icon, Prog_PreviewSize);
                    result->width = result->height = Prog_PreviewSize;
                }
                ReleaseScratch(scratch);
                job->result = result;
                return;
            }
        } else if (!input->folder && input->size <= Prog_ArchivePreviewBytes) {
            copy = Prog_ArchiveCopy(&job->arena, input->path, input->progress, &job->cancelToken);
        }
        String path = copy.length ? copy : input->path;
        // A folder's count is its subfolders' on Linux, not names it has.
        if (!input->folder && !input->archive && !copy.length) result->links = P_FileLinkCount(path);
        String start = {0}, torrent = {0};
        P_Image image = {0};
        P_FileArray items = {0};
        b32 model = !input->hex && !input->folder && !input->archive && Prog_ModelMesh(&job->arena, path, input->size, &job->cancelToken, &result->model);
        b32 media = !input->hex && !input->folder && !input->archive, audio = media && Prog_IsAudio(path), video = media && Prog_IsVideo(path);
        f64 seconds = 0, fps = 0;
        if (audio || video) result->media = Prog_MediaDetails(&job->arena, path, &job->cancelToken, &seconds, &fps, &result->start);
        result->seconds = seconds;
        result->fps = fps;
        // An audio file's tags to edit, where FFmpeg writes them whole, and its cover, drawn for the inspector beside its name.
        if (audio && Prog_AudioTagsWritable(path) && Prog_ReadAudioTags(&job->arena, path, &job->cancelToken, &result->tags) && result->tags.cover.length && !P_IsCancelled(&job->cancelToken)) {
            P_Image cover = {0};
            i32 coverWidth = 0, coverHeight = 0;
            if (Prog_AudioCover(&job->arena, path, &job->cancelToken, Prog_CoverSide, &cover, &coverWidth, &coverHeight)) {
                result->coverPixels = cover.pixels, result->coverWidth = cover.width, result->coverHeight = cover.height;
            }
        }
        if (input->archive) {
            // Counted up to the same limit as a listing; short of it, that is all there is.
            if (!P_IsCancelled(&job->cancelToken)) {
                P_ListArchive(&job->arena, path, Prog_PreviewArchiveItems, &job->cancelToken, &items);
                result->archiveTotals = Prog_ArchiveTotals(&items);
                result->archiveTotals.complete = items.header.count < Prog_PreviewArchiveItems;
                result->archiveCounted = true;
            }
        } else if (input->hex && !input->folder) {
            result->hex = P_ReadFileStart(&job->arena, path, Prog_HexPageBytes, &result->text);
        } else if (!input->folder && Prog__IsArchive(path) && P_ListArchive(&job->arena, path, Prog_PreviewArchiveItems, &job->cancelToken, &items)) {
            result->text = Prog_ArchiveListing(&job->arena, &items, items.header.count >= Prog_PreviewArchiveItems);
            result->archive = true;
        } else if (model) {
            // Before the text, which OBJ and glTF files read as; the mesh goes to the GPU when it arrives.
        } else if (!input->folder && path.length >= 4 && Prog__EqualFolded(StrFrom(path, path.length - 4), S(".pdf")) && !P_IsCancelled(&job->cancelToken) &&
                   P_LoadImageFile(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            // Its first page, before the text, which a PDF of plain ASCII would read as, and the sizes of all of them, to scroll through.
            result->pdfPages = P_PdfPages(&job->arena, path, Prog_MaxPdfPages, &result->pdfSizes);
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (audio && !P_IsCancelled(&job->cancelToken) && Prog_MediaWaveform(&job->arena, path, &job->cancelToken, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (!input->folder && !input->hex && Prog_IsTorrent(path) && P_ReadFile(&job->arena, path, &torrent) && Prog_ReadTorrent(&job->arena, torrent, &result->torrent)) {
            // Its files to choose from, which its bencoded bytes would show as a jumble.
        } else if (video && !P_IsCancelled(&job->cancelToken) && Prog_MediaFrame(&job->arena, path, seconds, &job->cancelToken, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (!input->folder && Prog_IsBlp(path) && Prog_LoadBlp(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            // A game's texture, which the system's pictures do not read.
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (!input->folder && Prog_IsSvg(path) && !P_IsCancelled(&job->cancelToken) &&
                   P_LoadImageFile(&job->arena, path, Prog_PreviewSvgSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            // Drawn, before the text its XML would read as.
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (!input->folder && Prog_IsOffice(path) && (result->text = Prog_OfficeText(&job->arena, path, input->size)).length) {
            // Word's prose wraps; a spreadsheet's columns stay lined up.
            result->document = Prog__EqualFolded(StrFrom(path, path.length - 5), S(".docx")) || Prog__EqualFolded(StrFrom(path, path.length - 5), S(".docm"));
            // A Word document's or a spreadsheet's text, which its zip of XML would otherwise show as bytes.
        } else if (!input->folder && P_ReadFileStart(&job->arena, path, Prog_PreviewBytes, &start) && Prog__LooksLikeText(start)) {
            // Whole where it fits, else its first window.
            result->text = start;
            result->readPath = path;
            String more = {0};
            if (input->size > start.length && P_ReadFileStart(&job->arena, path, Prog_TextWindow, &more) && more.length > start.length) {
                result->windowed = input->size > more.length;
                result->text = Prog__WholeLines(more, !result->windowed);
            }
        } else if (!input->folder && !P_IsCancelled(&job->cancelToken) &&
                   P_LoadImageFile(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
            result->pixels = image.pixels;
            result->width = image.width;
            result->height = image.height;
            result->image = true;
        } else if (!P_IsCancelled(&job->cancelToken)) {
            // A file without a picture of its own, such as a program or an archive, shows its bytes.
            Scratch scratch = GetScratchEx(&job->arena);
            b32 hex = !input->folder && !P_LoadFileThumbnail(scratch.arena, path, P_FileKind_File, Prog_PreviewSize, true, &job->cancelToken, &image);
            if (hex) {
                result->text = start;
                result->hex = true;
            } else if (image.pixels || P_LoadFileThumbnail(scratch.arena, path, input->folder ? P_FileKind_Directory : P_FileKind_File, Prog_PreviewSize, false, &job->cancelToken, &image)) {
                result->pixels = Prog_ResizeIcon(&job->arena, image, Prog_PreviewSize);
                result->width = result->height = Prog_PreviewSize;
            }
            ReleaseScratch(scratch);
        }
        // Where its lines start and, for code, what each starts inside of, here rather than as it is shown.
        if (result->text.length && !result->hex) {
            result->syntax = (u8)(result->archive ? Prog_Syntax_None : Prog_SyntaxForPath(input->path));
            result->lineCount = Prog_TextLines(&job->arena, result->text, (Prog_Syntax)result->syntax, 0, &result->lines, &result->lineStates);
        }
        job->result = result;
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
            Prog__RememberDevices(&job->arena, input, result);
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
            P_WriteFile(&job->arena, input->path, Prog__UpdateText(&job->arena, P_NowUnix(), result, result->notify ? result->version : input->newName));
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_UpdateInstall) {
        // The archive comes down into a folder in this run's own, and the executable in it takes the running one's place.
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        String run = P_RunFolder(&job->arena), created = {0};
        *error = run.length ? P_CreateItem(&job->arena, run, NoTr("Update"), true, &created) : (P_FileError){ 1, TrMark("There is no folder to download into.") };
        String folder = Prog_JoinPath(&job->arena, run, created), archive = Prog_JoinPath(&job->arena, folder, Prog__FolderName(input->name)), output = {0};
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
                    for (u64 m = 0; m < input->rowCount && !mapped; ++m) mapped = Prog__EqualFolded(input->names[m], shares.v[i].path);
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
    if (input->kind == Prog_JobKind_Play) {
        Prog_PlayAudio(&job->arena, input->path, input->offset, input->volume, input->held, input->progress, &job->cancelToken);
        return;
    }
    if (input->kind == Prog_JobKind_Video) {
        Prog_PlayVideo(&job->arena, input->path, input->video, &job->cancelToken);
        return;
    }
    if (input->kind == Prog_JobKind_VideoTiles) {
        Prog_VideoTiles *result = ArenaPushStruct(&job->arena, Prog_VideoTiles);
        *result = *input->tiles;
        Prog_ReadVideoTiles(&job->arena, input->path, result, &job->cancelToken);
        job->result = result;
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
    if (input->kind == Prog_JobKind_WarmMenu) {
        ProfileScope("WarmMenu") P_ContextMenuWarm(input->path, input->name);
        return;
    }
    if (input->kind == Prog_JobKind_Tidy) {
        P_RemoveStaleRunFolders();
        Prog_TidyTorrents(&job->arena, input->cache, input->paths, input->pathCount);
        b32 *waits = ArenaPushStruct(&job->arena, b32);
        *waits = P_RefreshInstallEntry();
        job->result = waits;
        return;
    }
    if (input->kind == Prog_JobKind_LongPaths) {
        P_SetLongPaths(input->confirm);
        return;
    }
    if (input->kind == Prog_JobKind_WarmPdf) {
        P_Image page = {0};
        i32 width = 0, height = 0;
        P_LoadImageFile(&job->arena, input->path, 64, &page, &width, &height);
        return;
    }
    if (input->kind == Prog_JobKind_PickCover) {
        String *picked = ArenaPushStruct(&job->arena, String);
        *picked = P_PickFile(&job->arena, input->name, input->path, S("*.jpg *.jpeg *.png *.webp *.bmp *.gif *.tif *.tiff"));
        job->result = picked;
        return;
    }
    if (input->kind == Prog_JobKind_ArchivePassword) {
        b32 *opens = ArenaPushStruct(&job->arena, b32);
        *opens = P_ArchiveCheckPassword(input->path, input->name, &job->cancelToken);
        job->result = opens;
        return;
    }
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
        Prog__SortDrives(&job->arena, input->drivesSeen, &drives);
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
            Prog_Entry *sorted = Prog__SortEntries(result->entries, buffer, result->count, input->sort, input->descending, Prog_FolderSort_Mixed, &job->cancelToken);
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
        Prog_Entry *sorted = Prog__SortEntries(result->entries, buffer, result->count, input->sort, input->descending, input->folderSort, &job->cancelToken);
        if (sorted) result->entries = sorted;
        else result->cancelled = true;
        return;
    }
    Arena drafts = {0};
    Prog__ListFolder(&job->arena, &drafts, input, result, &job->cancelToken);
    ArenaRelease(&drafts);
}

// What a finished job's input still holds for the window: an expanded listing's last rows, if they were never taken.
function void Prog__ReleaseJob(P_Job *job)
{
    Prog_JobInput *input = job->input;
    if (input && input->partial) {
        if (input->partial->ready) ArenaRelease(&input->partial->arena);
        P_MutexRelease(&input->partial->mutex);
        input->partial = NULL;
    }
    P_JobRelease(job);
}

function b32 Prog_TakeCompletions(Prog_State *state)
{
    b32 changed = false;
    u64 now = PlatformNowMicroseconds();
    Prog__EnsurePanel(state);
    u32 active = state->activePanel;
    // Saved settings apply at once.
    // The index is written into the same folder while a walk goes on, so only a change to the settings or the schemes applies them again.
    if (P_DirectoryWatchTakeChanged(&state->configWatch)) {
        // A language file made or taken away there changes the Language choices.
        Prog_ListLanguages(state);
        Scratch scratch = GetScratch();
        String text = {0};
        if (Prog__SettingsHash(state, &text, scratch.arena) != state->settingsHash) {
            Prog_ReloadSettingsFile(state);
            changed = true;
        }
        ReleaseScratch(scratch);
    }
    // Every panel watches its folder.
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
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
        Prog_JobInput *walking = state->directoryJob ? state->directoryJob->input : NULL;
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
                Prog__TakePartial(state, &listed, arena);
                changed = true;
            }
        }
    }
    Prog__UsePanel(state, active);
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
    Prog__TreeUpdate(state);
    // Drives are listed again every few seconds while the sidebar shows them, and at once when the system tells of one coming or going.
    if ((state->placesWanted || state->drivesChanged) && !state->placesJob && (state->drivesChanged || !state->placesTime || now - state->placesTime >= Millions(5))) {
        b32 clouds = !state->cloudsRead || state->drivesChanged;
        state->drivesChanged = false;
        state->placesTime = now;
        P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
        input->panel = Prog__PanelId(state);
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
            P_Job *job = P_JobCreate(&state->longJobs, Prog__DirectoryJob);
            Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
            input->kind = Prog_JobKind_IndexLoad;
            input->name = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
            job->input = input;
            state->indexLoadJob = job;
            P_JobSubmit(job);
        }
    }
    // The index waits while a panel walks a tree, which wants the disk to itself.
    b32 walking = state->directoryJob && ((Prog_JobInput *)state->directoryJob->input)->expanded;
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (i != state->currentPanel && state->panels[i].directoryJob) walking |= ((Prog_JobInput *)state->panels[i].directoryJob->input)->expanded;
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
                P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->kind = Prog_JobKind_IndexFinish;
                input->name = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_IndexFile);
                input->path = StrFormat(&job->arena, "%S.walk", input->name);
                job->input = input;
                P_JobSubmit(job);
            }
        } else {
            P_Job *job = P_JobCreate(&state->longJobs, Prog__DirectoryJob);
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
    Prog__RestIndex(state, now);
    changed |= Prog_ServersTick(state, now);
    changed |= Prog_OpenedTick(state, now);
    u64 fetched = 0, pulled = 0;
    String fetchedRoot = {0}, pulledRoot = {0};
    for (P_Job *job; (job = P_JobTakeCompleted(&state->jobs)) != NULL || (job = P_JobTakeCompleted(&state->thumbnailJobs)) != NULL ||
                     (job = P_JobTakeCompleted(&state->toolJobs)) != NULL || (job = P_JobTakeCompleted(&state->tagJobs)) != NULL ||
                     (job = P_JobTakeCompleted(&state->longJobs)) != NULL;) {
        Prog_JobInput *input = job->input;
        // Results about a panel's folder go to that panel, and are dropped once it is closed.
        b32 windowWide = input->kind == Prog_JobKind_TorrentProgress || input->kind == Prog_JobKind_Icons || input->kind == Prog_JobKind_Inspect || input->kind == Prog_JobKind_GoTo || input->kind == Prog_JobKind_Index || input->kind == Prog_JobKind_Places || input->kind == Prog_JobKind_SidebarTree || input->kind == Prog_JobKind_Save || input->kind == Prog_JobKind_WarmMenu || input->kind == Prog_JobKind_WarmPdf || input->kind == Prog_JobKind_Tidy || input->kind == Prog_JobKind_LongPaths || input->kind == Prog_JobKind_IndexRefresh || input->kind == Prog_JobKind_ArchivePassword || input->kind == Prog_JobKind_Play || input->kind == Prog_JobKind_Video || input->kind == Prog_JobKind_VideoTiles ||
                         (input->kind == Prog_JobKind_FilesList && !input->miller) || input->kind == Prog_JobKind_Fonts;
        u32 owner = windowWide || !input->panel ? state->activePanel : Prog_PanelIndex(state, input->panel);
        // What the window keeps of a job, a transfer card, the pull button or the fetch under way, lets go of it first.
        // One whose panel is closed then leaves none of them behind.
        for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->transfers[i].job == job) state->transfers[i].job = NULL;
        // A torrent's download that is over, done, failed or stopped, is not started again by the next run, which one a quit cut short is, and
        // the next one waiting takes its slot.
        if (input->kind == Prog_JobKind_Transfer && input->transferOp == Prog_TransferOp_Torrent) {
            Prog__NoteTorrent(state, input->paths[0], (String){0}, false);
            Prog__StartWaitingTorrents(state);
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
            Prog__ReleaseJob(job);
            continue;
        }
        Prog__UsePanel(state, owner);
        if (input->kind == Prog_JobKind_Icons) {
            Prog__TakeIcons(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_Preview && input->draft) {
            // The picture shows roughly while all of it is read, which is only asked for now, so that going through a folder of photos does not
            // read each of them whole.
            if (job == state->previewJob) {
                const Prog_Preview *draft = job->result;
                state->previewJob = NULL;
                if (draft && draft->pixels) {
                    Prog__DropModel(&state->model);
                    state->previewHeld = 0;
                    Prog__KeepPicture(state, draft);
                    state->previewDraft = state->previewPicture;
                    changed = true;
                }
                Prog__SubmitPreviewJob(state, state->previewPath, false, false, input->size, input->again, false, false);
            }
        } else if (input->kind == Prog_JobKind_Preview) {
            // Only the latest one is shown; the texture is made on first use and refilled after, and the last picture, kept up while it
            // was read, goes unless it brought one.
            const Prog_Preview *preview = job->result;
            // The item shown, read again as it changed, takes its own place: the bytes in sight, the model's turn and what is selected, while
            // that is still the same, stay.
            b32 again = job == state->previewJob && preview && input->again;
            // One that could not be read, as while another program holds or replaces it, leaves what is shown, and so does one on a server that
            // did not come down, as when it grew too large to unasked.
            b32 unread = again && input->size && !preview->text.length && !preview->pixels && !preview->model.indexCount && !preview->torrent.fileCount;
            if (unread || (again && !input->folder && P_IsServerPath(input->path) && !preview->copy.length)) {
                state->previewJob = NULL;
                state->previewTook = now - Min(state->previewSubmitted, now);
                again = false;
            }
            Prog_ModelView turned = state->model;
            u64 anchor = state->previewAnchor, caret = state->previewCaret, base = state->hexBase, selected = Max(anchor, caret);
            b32 focused = state->previewTextFocus;
            b32 same = again && (preview->hex ? state->previewHex && selected <= input->size
                                              : selected <= Min(state->previewText.length, preview->text.length) && !MemCompare(state->previewText.value, preview->text.value, selected));
            if (again) {
                Prog__ClearPreview(state, state->previewPath);
                state->hexSize = input->size;
                R_TextureRelease(state->videoTexture);
                state->videoTexture = (R_TextureHandle){0};
                state->videoHash = 0;
                Prog__DropStrip(state);
            }
            if (job == state->previewJob) {
                state->previewTook = now - Min(state->previewSubmitted, now);
                state->previewPicture = state->previewImage = state->previewWaveform = state->previewVector = state->previewDropped = state->previewDraft = false;
                Prog__DropModel(&state->model);
                state->previewHeld = 0;
                // The last picture, kept up until now, takes no memory under what is not one.
                if (!preview || !preview->pixels) {
                    R_TextureRelease(state->previewTexture);
                    state->previewTexture = (R_TextureHandle){0};
                }
            }
            if (job == state->previewJob && preview) {
                state->previewOffered = preview->offered;
                state->previewCopy = StrCopy(&state->previewArena, preview->copy);
            }
            if (job == state->previewJob && preview && preview->hex) {
                // Its first page, and room for the rest as they are read.
                state->previewJob = NULL;
                state->hexPageCount = (state->hexSize + Prog_HexPageBytes - 1) / Prog_HexPageBytes;
                state->hexPages = ArenaPushArray(&state->previewArena, Max(state->hexPageCount, (u64)1), u8 *);
                Prog_KeepHexPage(state, 0, preview->text);
                state->previewHex = true;
                state->previewLinks = preview->links;
                changed = true;
            } else if (job == state->previewJob && preview) {
                state->previewJob = NULL;
                // A big file's window goes in an arena of its own, which the next window's replaces.
                ArenaClear(&state->textWindowArena);
                Arena *textArena = preview->windowed ? &state->textWindowArena : &state->previewArena;
                ++state->textVersion;
                state->previewText = StrCopy(textArena, preview->text);
                state->previewMedia = StrCopy(&state->previewArena, preview->media);
                state->previewSeconds = preview->seconds;
                state->previewFps = preview->fps;
                state->previewStart = preview->start;
                state->previewLinks = preview->links;
                state->previewTags = preview->tags;
                for (u32 t = 0; t < Prog_AudioTagCount; ++t) state->previewTags.values[t] = StrCopy(&state->previewArena, preview->tags.values[t]);
                state->previewTags.cover = StrCopy(&state->previewArena, preview->tags.cover);
                R_TextureRelease(state->previewCover);
                state->previewCover = preview->coverPixels ? R_TextureCreateRGBA(preview->coverWidth, preview->coverHeight, preview->coverPixels) : (R_TextureHandle){0};
                if (state->previewCover.u64[0]) R_TextureSmooth(state->previewCover);
                state->previewAnchor = state->previewCaret = 0;
                state->previewTextFocus = false;
                state->previewHex = false;
                state->previewArchive = preview->archive;
                state->previewDocument = preview->document;
                if (preview->model.indexCount) {
                    const Prog_ModelShape *shape = &preview->model;
                    // A new model starts from the view the fixed previews had: turned 30 degrees and tipped 20.
                    state->model.yaw = 0.5235988f, state->model.pitch = 0.3490659f, state->model.zoom = 1;
                    state->model.shownZoom = 0;
                    state->model.mesh = R_MeshCreate(shape->positions, shape->uvs, shape->colors, shape->vertexCount, shape->indices, shape->indexCount);
                    state->model.images = ArenaPushArray(&state->model.arena, Max(shape->imageCount, 1u), R_TextureHandle);
                    state->model.imageCount = shape->imageCount;
                    for (u32 i = 0; i < shape->imageCount; ++i) {
                        state->model.images[i] = R_TextureCreateRGBA(shape->images[i].width, shape->images[i].height, shape->images[i].pixels);
                        R_TextureSmooth(state->model.images[i]);
                    }
                    state->model.parts = ArenaPushArray(&state->model.arena, Max(shape->partCount, 1u), R_MeshPart);
                    state->model.partCount = shape->partCount;
                    state->model.seeTriangles = 0;
                    for (u32 i = 0; i < shape->partCount; ++i) {
                        const Prog_MeshPart *part = &shape->parts[i];
                        u32 c = part->color;
                        state->model.parts[i] = (R_MeshPart){ .first = part->first, .count = part->count, .blend = part->blend,
                                                              .color = { (f32)(c & 0xFF) / 255, (f32)((c >> 8) & 0xFF) / 255, (f32)((c >> 16) & 0xFF) / 255,
                                                                         part->blend ? (f32)(c >> 24) / 255 : 1 } };
                        if (part->image < shape->imageCount) state->model.parts[i].texture = state->model.images[part->image];
                        if (part->blend) state->model.seeTriangles += part->count / 3;
                    }
                    // The see-through triangles as they came, to be put in order from the farthest as the view turns.
                    state->model.seeIndices = ArenaPushArrayNoZero(&state->model.arena, Max(state->model.seeTriangles, (u64)1) * 3, u32);
                    state->model.seeMiddles = ArenaPushArrayNoZero(&state->model.arena, Max(state->model.seeTriangles, (u64)1) * 3, f32);
                    for (u32 i = 0, at = 0; i < shape->partCount; ++i) {
                        const Prog_MeshPart *part = &shape->parts[i];
                        if (!part->blend) continue;
                        for (u64 t = 0; t < part->count / 3; ++t, ++at) {
                            const u32 *corner = shape->indices + part->first + t * 3;
                            MemCopy(state->model.seeIndices + (u64)at * 3, corner, 12);
                            for (u32 k = 0; k < 3; ++k) {
                                state->model.seeMiddles[(u64)at * 3 + k] = (shape->positions[(u64)corner[0] * 3 + k] + shape->positions[(u64)corner[1] * 3 + k] +
                                                                            shape->positions[(u64)corner[2] * 3 + k]) / 3;
                            }
                        }
                    }
                    MemCopy(state->model.center, preview->model.center, sizeof(state->model.center));
                    state->model.radius = preview->model.radius;
                    state->model.zUp = preview->model.zUp;
                    state->model.stale = true;
                    state->previewHeld += (u64)shape->vertexCount * 24 + shape->indexCount * sizeof(u32) + state->model.seeTriangles * 24;
                    for (u32 i = 0; i < shape->imageCount; ++i) state->previewHeld += (u64)shape->images[i].width * (u64)shape->images[i].height * 4;
                }
                state->previewArchiveTotals = preview->archiveTotals;
                state->previewArchiveCounted = preview->archiveCounted;
                // A torrent's files, ticked as its download last chose them, or all of them.
                const Prog_TorrentInfo *torrent = &preview->torrent;
                if (torrent->fileCount) {
                    state->torrent = (Prog_TorrentInfo){ .name = StrCopy(&state->previewArena, torrent->name), .size = torrent->size, .fileCount = torrent->fileCount };
                    state->torrent.files = ArenaPushArray(&state->previewArena, torrent->fileCount, Prog_TorrentFile);
                    for (u32 i = 0; i < torrent->fileCount; ++i) {
                        state->torrent.files[i] = torrent->files[i];
                        state->torrent.files[i].path = StrCopy(&state->previewArena, torrent->files[i].path);
                    }
                    state->torrentSkip = ArenaPushArray(&state->previewArena, torrent->fileCount, b8);
                    Prog_TorrentSkip(Prog__SavedSelection(state, state->previewPath), &state->torrent, state->torrentSkip);
                }
                // Where its lines start and, for code, what each starts inside of, from the job; the rest of the colors come for the lines in sight
                // as they are drawn. A big file's lines are counted in a job of their own.
                u32 lines = preview->lineCount;
                state->previewLines = ArenaPushArray(textArena, lines + 1, u32);
                if (preview->lines) MemCopy(state->previewLines, preview->lines, (u64)(lines + 1) * sizeof(u32));
                state->previewLineCount = lines;
                state->previewSyntax = preview->syntax;
                state->previewLineStates = preview->lineStates ? ArenaPushArrayNoZero(textArena, lines + 1, u8) : NULL;
                if (preview->lineStates) MemCopy(state->previewLineStates, preview->lineStates, (u64)lines + 1);
                state->previewWindowed = preview->windowed;
                if (preview->windowed) {
                    state->previewSize = input->size;
                    state->previewOffset = state->previewFirstLine = 0;
                    state->textReadPath = StrCopy(&state->previewArena, preview->readPath);
                    Prog__RequestTextIndex(state);
                }
                if (preview->pixels) {
                    Prog__KeepPicture(state, preview);
                    if (preview->pdfPages && state->previewPicture) {
                        state->pdf.sizes = ArenaPushArray(&state->previewArena, (u64)preview->pdfPages * 2, f32);
                        MemCopy(state->pdf.sizes, preview->pdfSizes, (u64)preview->pdfPages * 2 * sizeof(f32));
                        state->pdf.pageCount = preview->pdfPages;
                    }
                }
                changed = true;
            }
            if (again) {
                state->hexBase = Min(base, input->size);
                if (same) state->previewAnchor = anchor, state->previewCaret = caret, state->previewTextFocus = focused;
                if (turned.zoom > 0 && preview->model.indexCount) state->model.yaw = turned.yaw, state->model.pitch = turned.pitch, state->model.zoom = turned.zoom;
            }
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
                if (status->behind >= 0) Prog__FetchGit(state, status->root);
                // The repository is watched, its whole tree where the system can and its .git folder, so that a change anywhere in it, a
                // commit or a checkout asks for its status again.
                u64 watched = status->root.length ? MapHashBytes(status->root.value, status->root.length) : 0;
                if (watched != state->gitWatched) {
                    P_DirectoryWatchStop(&state->gitWatch);
                    P_DirectoryWatchStop(&state->gitDirWatch);
                    state->gitWatched = watched;
                    if (watched) {
                        P_DirectoryWatchStartTree(&state->gitWatch, status->root, state->jobs.wake, state->jobs.wakeUser);
                        P_DirectoryWatchStart(&state->gitDirWatch, Prog_JoinPath(&state->frameArena, status->root, S(".git")), state->jobs.wake, state->jobs.wakeUser);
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
        } else if (input->kind == Prog_JobKind_Usage) {
            // The scan finished takes the place of the one shown, its root open and chosen.
            Prog_Usage *result = job->result;
            if (state->usageJob == job) {
                state->usageJob = NULL;
                if (result) {
                    ArenaRelease(&state->usage.arena);
                    state->usage = *result;
                    state->usage.arena = job->arena;
                    job->arena = (Arena){0};
                    state->usageOpen = ArenaPushArray(&state->usage.arena, state->usage.folderCount + 1, b8);
                    state->usageOpen[0] = true;
                    state->usageSelected = 0;
                    state->usageType = state->usageHover = state->usageFile = UINT32_MAX;
                    state->usagePress = 0;
                    state->usageCellsFor = (R_Rect){0};
                }
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_SidebarTree) {
            // A listing that failed leaves the subfolders found before.
            u32 node = Prog_TreeNodeOf(state, input->path, false);
            if (state->treeListings) --state->treeListings;
            if (node != UINT32_MAX) {
                state->treeNodes.v[node].listing = false;
                if (job->result) Prog__TreeTake(state, input->path, input->names, input->rows, input->rowCount);
                if (state->treeNodes.v[node].again) {
                    state->treeNodes.v[node].again = false;
                    Prog__TreeList(state, node);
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
                    Prog__SetRecents(state, paths, ranks, kept);
                    if (state->storeRecents == Prog_StoreRecents_Persistent) Prog__SaveList(state, Prog_RecentsFile, state->recents);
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
                Prog__NextRepoStatus(state);
                Prog__NextRepoFetch(state);
            }
        } else if (input->kind == Prog_JobKind_PdfPage) {
            if (state->pdf.job == job) state->pdf.job = NULL;
            const P_Image *image = job->result;
            if (image && image->pixels && state->pdf.pageCount && StrIsEqual(input->path, state->previewPath)) Prog__KeepPdfPage(state, (u32)input->offset, *image);
            changed = true;
        } else if (input->kind == Prog_JobKind_TextWindow) {
            // A big file's next window takes the place of the last, in the job's arena; the same line stays at the top, or the window's
            // first does when it was gone to, and the selection, of the window before, goes.
            if (state->textWindowJob == job) state->textWindowJob = NULL;
            const Prog_Preview *window = job->result;
            if (window && window->text.length && state->previewWindowed && StrIsEqual(input->path, state->textReadPath) && !P_IsCancelled(&job->cancelToken)) {
                // The lines the filter found are worked out again over the window when shown.
                Prog_ShowTextWindow(state);
                ArenaRelease(&state->textWindowArena);
                state->textWindowArena = job->arena;
                job->arena = (Arena){0};
                if (state->textJump) state->inspectorResetScroll = true;
                else state->textKeepTop = true;
                state->textJump = false;
                ++state->textVersion;
                state->previewText = window->text;
                state->previewLines = window->lines;
                state->previewLineStates = window->lineStates;
                state->previewLineCount = window->lineCount;
                state->previewOffset = input->offset;
                state->previewFirstLine = input->line;
                state->previewKept = state->previewRows = NULL;
                state->findMatches = NULL;
                state->findCount = 0;
                state->previewRowColumns = 0;
                state->previewAnchor = state->previewCaret = 0;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_TextFind) {
            // Only the latest, which the view shows in place of the window while its filter stays as it was.
            const Prog_FoundLines *found = job->result;
            if (state->textFindJob == job && found && found->done && state->previewWindowed && StrIsEqual(input->path, state->textReadPath)) {
                Prog_ShowTextWindow(state);
                ArenaRelease(&state->textFindArena);
                state->textFindArena = job->arena;
                job->arena = (Arena){0};
                state->textFind = *found;
                changed = true;
            }
            if (state->textFindJob == job) state->textFindJob = NULL;
        } else if (input->kind == Prog_JobKind_TextIndex) {
            // The count goes on while its tab is hidden, which then keeps it.
            Prog_Tab *hidden = NULL;
            if (state->textIndexJob == job) state->textIndexJob = NULL;
            for (u32 t = 0; t < state->tabCount && state->tabs && !hidden; ++t) {
                if (t != state->activeTab && state->tabs[t].textIndexJob == job) hidden = &state->tabs[t], hidden->textIndexJob = NULL;
            }
            const Prog_TextIndex *index = job->result;
            if (hidden && index && index->done && hidden->previewWindowed && StrIsEqual(input->path, hidden->textReadPath)) {
                ArenaRelease(&hidden->textIndexArena);
                hidden->textIndexArena = job->arena;
                job->arena = (Arena){0};
                hidden->textIndex = *index;
            } else if (!hidden && index && index->done && state->previewWindowed && StrIsEqual(input->path, state->textReadPath)) {
                ArenaRelease(&state->textIndexArena);
                state->textIndexArena = job->arena;
                job->arena = (Arena){0};
                state->textIndex = *index;
                state->previewTook = now - Min(state->previewSubmitted, now);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_BulkTags) {
            // Only the latest one is shown, its arena kept for what it read.
            const Prog_BulkTags *bulk = job->result;
            if (job == state->bulkJob && bulk && !P_IsCancelled(&job->cancelToken)) {
                state->bulkJob = NULL;
                ArenaRelease(&state->bulkArena);
                state->bulkArena = job->arena;
                job->arena = (Arena){0};
                state->bulk = *bulk;
                R_TextureRelease(state->bulkCover);
                state->bulkCover = bulk->coverPixels ? R_TextureCreateRGBA(bulk->coverWidth, bulk->coverHeight, bulk->coverPixels) : (R_TextureHandle){0};
                if (state->bulkCover.u64[0]) R_TextureSmooth(state->bulkCover);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_HexPage) {
            if (state->hexPageJob == job) state->hexPageJob = NULL;
            const String *bytes = job->result;
            u64 page = input->offset / Prog_HexPageBytes;
            if (bytes && state->previewHex && StrIsEqual(input->path, state->previewPath)) Prog_KeepHexPage(state, page, *bytes);
            changed = true;
        } else if (input->kind == Prog_JobKind_HexFind) {
            // What it found is selected and gone to; nothing found says so.
            // One a tab switch stopped says nothing, as a stopped look finds nothing.
            b32 latest = state->hexFindJob == job;
            if (latest) state->hexFindJob = NULL;
            const u64 *found = job->result;
            if (latest && found && state->previewHex && StrIsEqual(input->path, state->previewPath)) {
                if (*found != UINT64_MAX) {
                    state->previewAnchor = *found;
                    state->previewCaret = *found + input->name.length;
                    state->hexJumpTo = *found;
                    state->previewTextFocus = true;
                } else {
                    Prog_Notify(state, Prog_NoticeKind_Info, S("hex.notfound"), Tr("Not found"), StrFormat(&state->frameArena, TrF("Nothing in it matches \"%S\"."), input->newName));
                }
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Open) {
            P_FileError *error = job->result;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("open.failed"), StrFormat(&state->frameArena, TrF("Couldn't open \"%S\""), Prog__FolderName(input->path)), error->message);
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
                Prog__FollowMoved(state, &from, &to, 1);
                Prog_IndexRefresh(state, input->path);
                Prog_TreeChanged(state, input->path);
                Prog__ServerListsChanged(state, input->path, false);
                state->placesTime = 0;
                // The folder shown, renamed from the sidebar, goes on showing under its new name.
                if (Prog__IsUnder(state->directory.path, from)) {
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
            Prog__ServerListsChanged(state, input->path, false);
            if (input->move || input->kind == Prog_JobKind_Trash || input->kind == Prog_JobKind_Delete) {
                String last = input->path;
                for (u64 i = 0; i < input->pathCount; ++i) {
                    String parent = Prog_ParentPath(input->paths[i]);
                    if (!StrIsEqual(parent, last)) {
                        Prog_IndexRefresh(state, parent);
                        Prog_TreeChanged(state, parent);
                        Prog__ServerListsChanged(state, parent, false);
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
                Prog_Notify(state, harmless ? Prog_NoticeKind_Warning : Prog_NoticeKind_Error, Prog__NoticeKey(&state->frameArena, verb), failed, error.message);
            } else if (created) {
                // The new item is selected once the listing shows it, and a new file or folder renamed.
                String name = Prog__ListedName(&state->frameArena, state, input->path, ((Prog_Created *)job->result)->name);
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
                    Prog__UsePanel(state, panel);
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
                Prog__UsePanel(state, current);
            }
            // A torrent's files are read once more when its download is over, to show what it left.
            if (input->transferOp == Prog_TransferOp_Torrent && StrIsEqual(state->previewPath, input->paths[0])) state->torrentRead = false;
            // One downloaded whole goes to the bin when the settings say so, as nothing more comes from it; the bin gives it back.
            if (input->transferOp == Prog_TransferOp_Torrent && !error.code && !P_IsCancelled(&job->cancelToken) && state->deleteFinishedTorrents &&
                Prog__TorrentWhole(input->paths[0], input->name)) {
                Prog__FileJobOp(state, Prog_JobKind_Trash, input->paths, 1, Prog_ParentPath(input->paths[0]), false, (String){0}, Prog_TransferOp_None);
            }
            // Copies, moves and new items that went through can be undone.
            if (!error.code && input->kind == Prog_JobKind_Transfer && job->result) {
                const Prog_Transferred *result = job->result;
                // A new archive is selected and renamed once the listing shows it, as a new folder is, its name before .zip ready to be typed over.
                String packed = input->transferOp == Prog_TransferOp_Pack && result->placed.header.count == 1 ? Prog_EntryLeaf(result->placed.v[0]) : (String){0};
                if (packed.length) packed = Prog__ListedName(&state->frameArena, state, input->path, packed);
                // The first item placed, past any merged into one already there, which has no place of its own.
                u64 shown = 0;
                while (shown < result->placed.header.count && !result->placed.v[shown].length) ++shown;
                if (packed.length && Prog_SelectNext(state, packed)) {
                    state->selectRename = true;
                } else if (shown < result->placed.header.count && Prog__ListedName(&state->frameArena, state, input->path, Prog__FolderName(result->placed.v[shown])).length &&
                           !Prog__WentOn(state, &state->frameArena, input->focusedAtStart)) {
                    // Not while the user has gone on to another item since it started, which they keep.
                    // What was pasted into the folder shown is selected once its listing shows it, all of it; a torrent fetched for its
                    // files to be chosen shows them in the inspector.
                    if (input->transferOp == Prog_TransferOp_TorrentFetch) state->previewShown = true;
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < result->placed.header.count; ++i) {
                        if (!result->placed.v[i].length) continue;
                        String name = Prog__ListedName(&state->frameArena, state, input->path, Prog__FolderName(result->placed.v[i]));
                        ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, name));
                    }
                }
                if (result->placed.header.count == input->pathCount) {
                    Prog_PushUndo(state, input->move ? Prog_UndoKind_Move : Prog_UndoKind_Copy, input->move ? input->paths : NULL, result->placed.v, input->pathCount);
                    if (input->move) Prog__FollowMoved(state, input->paths, result->placed.v, input->pathCount);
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
                if (restored && done->count) Prog__PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, NULL, done->to, done->count);
            } else if (input->undo.kind == Prog_UndoKind_Trash) {
                // Back out of the bin, or into it again, which the other stack then reverses; what came back is selected where it shows.
                const Prog_Undo *done = &input->undo;
                Prog__PushReversed(state, input->redo, overtaken, overtakenAt, Prog_UndoKind_Trash, NULL, done->to, done->count);
                Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
                if (!input->redo) {
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < done->count; ++i) {
                        if (Prog__SamePath(Prog_ParentPath(done->to[i]), state->directory.path)) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, Prog_EntryLeaf(done->to[i])));
                    }
                }
            } else if (input->undo.kind == Prog_UndoKind_Create || input->undo.kind == Prog_UndoKind_Copy) {
                // New items and copies went to the bin, or came back out of it, which the other stack then reverses; what came back is selected where it shows.
                const Prog_Undo *done = &input->undo;
                Prog__PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, NULL, done->to, done->count);
                Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
                if (input->redo) {
                    ArenaClear(&state->pickArena);
                    state->pickNames = (ArrayStr){0};
                    for (u64 i = 0; i < done->count; ++i) {
                        if (Prog__SamePath(Prog_ParentPath(done->to[i]), state->directory.path)) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, Prog_EntryLeaf(done->to[i])));
                    }
                }
            } else if (input->undo.kind == Prog_UndoKind_Rename || input->undo.kind == Prog_UndoKind_Move) {
                // The items are back at `from`, so the way back to `to` is the same step the other way round.
                const Prog_Undo *done = &input->undo;
                Prog__FollowMoved(state, done->to, done->from, done->count);
                Prog__PushReversed(state, input->redo, overtaken, overtakenAt, (Prog_UndoKind)done->kind, done->to, done->from, done->count);
            }
            for (u64 i = 0; i < input->undo.count; ++i) {
                if (input->undo.from) Prog__ServerListsChanged(state, Prog_ParentPath(input->undo.from[i]), false);
                if (input->undo.to) Prog__ServerListsChanged(state, Prog_ParentPath(input->undo.to[i]), false);
            }
            Prog_Reload(state);
            // The presses that came while it ran go on, a step each, unless this one failed.
            if (moreUndo && !(error && error->code)) {
                Prog__ReverseLast(state, state->undoMoreRedo);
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
                u32 folder = Prog__IndexFind(&state->index, input->path);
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
            Prog__ServerReplied(state, job);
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
            Prog__ServerFileOpened(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_ServerSave) {
            Prog__ServerFileSaved(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_PickKey) {
            if (state->serverKeyJob == job) state->serverKeyJob = NULL;
            const String *picked = job->result;
            if (picked && picked->length) Prog__ServerKeyPicked(state, *picked);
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
                if (state->paletteOpen && state->paletteMode == Prog_PaletteMode_Fonts && !state->palette.length) Prog__OpenFontPicker(state, (Prog_Option)state->fontOption);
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
                if (!column->watch.native) P_DirectoryWatchStart(&column->watch, column->path, state->jobs.wake, state->jobs.wakeUser);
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
        } else if (input->kind == Prog_JobKind_Inspect) {
            if (state->tipJob == job) state->tipJob = NULL;
            if (job->result && StrIsEqual(input->path, state->tipPath) && !P_IsCancelled(&job->cancelToken)) {
                state->tip = *(Prog_Inspected *)job->result;
                state->tipKnown = true;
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
                Prog__LeaveLostDrives(state, state->drives, result->drives);
                Prog__RelistDrives(state, state->drives, result->drives);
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
                        for (u64 k = 0; k < result->places.header.count && !known; ++k) known = Prog__EqualFolded(result->places.v[k].path, state->clouds.v[c].path);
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
                Prog__OrderPlaces(state);
                Prog__OrderDrives(state, &result->drives);
                state->drives = result->drives;
                state->pathRoots = result->roots;
                for (u64 c = 0; c < state->clouds.header.count; ++c) ArrayPush(&state->placesArena, state->pathRoots, state->clouds.v[c].path);
                state->searchPlaces = result->searched;
                state->missingBookmarks = result->missing;
                Prog__RequestShares(state);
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
                Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog__FolderName(input->path)), error->message);
                changed = true;
            }
            const String files[] = { Prog_BookmarksFile, Prog_RecentsFile, Prog_FolderViewsFile, Prog_MenuPinsFile, Prog_QuickCommandsFile, Prog_MutedNoticesFile, Prog_MenuHiddenFile,
                                     Prog_MenuOrderFile, Prog_TorrentsFile, Prog_PlacesHiddenFile, Prog_PlacesOrderFile, Prog_UserGroupsFile };
            u32 slot = Prog__SaveSlot(Prog_EntryLeaf(input->path));
            state->saving[slot] = false;
            if (state->saveAgain[slot]) {
                state->saveAgain[slot] = false;
                if (slot == 12) Prog_SaveServers(state);
                else Prog__SaveList(state, files[slot], slot == 1 ? state->recents : slot == 2 ? state->folderViews : slot == 3 ? state->menuPins : slot == 4 ? state->quickCommands : slot == 5 ? state->mutedNotices
                                                 : slot == 6 ? state->menuHidden : slot == 7 ? state->menuOrder : slot == 8 ? state->torrents : state->bookmarks);
            }
        } else if (input->kind == Prog_JobKind_WarmMenu || input->kind == Prog_JobKind_WarmPdf) {
        } else if (input->kind == Prog_JobKind_Tidy) {
            const b32 *waits = job->result;
            if (waits && *waits) Prog_NotifyWinEKey(state);
        } else if (input->kind == Prog_JobKind_PickCover) {
            state->pickingCover = false;
            const String *picked = job->result;
            if (picked && picked->length) Prog_SetCover(state, input->paths, input->pathCount, *picked);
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
                        Prog__UsePanel(state, p);
                        // An inspector showing it reads it again, for its counts.
                        if (StrIsEqual(state->previewPath, input->path)) state->previewPath = (String){0};
                        if (p == back) continue;
                        String shown = state->directory.path;
                        if (shown.length >= input->path.length && StrIsEqual(StrFromTo(shown, 0, (i64)input->path.length), input->path) &&
                            (shown.length == input->path.length || shown.value[input->path.length] == '/')) {
                            Prog_Reload(state);
                        }
                    }
                    Prog__UsePanel(state, back);
                } else {
                    state->passwordWrong = true;
                    state->password.anchor = 0;
                    state->password.cursor = state->password.length;
                }
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_Play) {
            // A video whose sound is over, or that has none, goes on by the clock from where the sound left it; not for the sound of a
            // seek's, which another took the place of.
            if (job == state->playerJob) {
                state->playerJob = NULL;
                if (state->videoJob && !state->videoWall) Prog_VideoWallClock(state);
            }
        } else if (input->kind == Prog_JobKind_Video) {
            if (job == state->videoJob) {
                state->videoJob = NULL, state->video = NULL;
                // One that gave no frame lets the sound go on alone.
                if (state->videoWaiting) state->videoWaiting = false, atomic_store(&state->playerHeld, false);
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_VideoTiles) {
            Prog__TakeVideoTiles(state, job);
            changed = true;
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
                refiltered = Prog__SortByTotals(state);
            }
            Prog__MeasureFolders(state);
            // Groups by the totals take the folders out of Unknown once all are measured, rather than moving rows at every batch, unless the sort just grouped them.
            if (took && !state->measureJob && !refiltered) Prog__RegroupByTotals(state);
        } else if (input->generation == state->generation) {
            state->directoryJob = NULL;
            state->loading = false;
            state->listTook = PlatformNowMicroseconds() - Min(state->listStarted, PlatformNowMicroseconds());
            changed = true;
            Prog_Directory *result = job->result;
            if (result && !result->cancelled && !P_IsCancelled(&job->cancelToken)) {
                // A listing that went through ends the error of one that did not, or any error once the panel shows another folder, but
                // not that of an operation in this folder, which a refresh as the operation changes the folder would otherwise hide.
                if (state->errorListing || result->error.code || !StrIsEqual(state->directory.path, result->path)) {
                    ArenaClear(&state->errorArena);
                    state->error = (String){0};
                    state->errorListing = false;
                }
                // A folder whose server is not connected keeps what it showed, or shows empty in its place, until it is, which is seen to.
                if (result->error.code == P_ServerOffline) {
                    b32 kept = StrIsEqual(state->directory.path, result->path) && !Prog_ServerParted(state, result->path);
                    result->error = (P_FileError){0};
                    result->offline = true;
                    Prog__ServerWanted(state, result->path);
                    if (kept) {
                        state->directory.offline = true;
                        state->sort = state->directory.sort;
                        state->descending = state->directory.descending;
                        state->folderSort = state->directory.folderSort;
                        state->showHidden = state->directory.showHidden;
                        Prog__ReleaseJob(job);
                        continue;
                    }
                }
                if (result->error.code && result->gone && !input->addHistory) {
                    // Nothing above it to show, the tab goes where a new one opens, This PC in place of the folder it showed.
                    Prog_RequestDirectory(state, Prog_NewTabPath(state, &state->frameArena, Prog_ThisPC), true, 0);
                } else if (result->error.code) {
                    state->errorListing = true;
                    // The path as the system writes it.
                    state->error = StrFormat(&state->errorArena, "%S: %S", P_NativePath(&state->frameArena, input->path), Prog_Tr(result->error.message));
                    state->sort = state->directory.sort;
                    state->descending = state->directory.descending;
                    state->folderSort = state->directory.folderSort;
                    state->showHidden = state->directory.showHidden;
                } else {
                    b32 samePath = StrIsEqual(state->directory.path, result->path);
                    String focus = state->hasFocus ? state->directory.entries[state->focusedRow].file.name : (String){0};
                    u64 oldFocusedRow = state->focusedRow;
                    String anchor = state->hasAnchor ? state->directory.entries[state->anchorRow].file.name : (String){0};
                    struct { MapHeader header; struct { String key; b32 value; } *v; } selected = {0};
                    if (samePath) {
                        for (u64 i = 0; i < state->directory.count; ++i) {
                            if (state->directory.entries[i].selected) MapsPut(&state->frameArena, selected, state->directory.entries[i].file.name, true);
                        }
                    }
                    // After a shell command, the one item it created is selected, and renamed after one of New's, as in Explorer.
                    // Commands such as Send to a zip may finish after this listing, so the wait spans a few.
                    b32 renameCreated = samePath && now < state->renameCreatedUntil;
                    if (!renameCreated) state->renameCreatedUntil = 0;
                    struct { MapHeader header; struct { String key; b32 value; } *v; } known = {0};
                    if (renameCreated) {
                        for (u64 i = 0; i < state->directory.count; ++i) MapsPut(&state->frameArena, known, state->directory.entries[i].file.name, true);
                    }
                    // Refreshes keep the totals of folders that were not modified, so a busy folder is not walked again and again; an expanded
                    // listing counted them itself.
                    struct { MapHeader header; struct { String key; Prog_Entry *value; } *v; } totals = {0};
                    if (samePath && !result->expanded) {
                        for (u64 i = 0; i < state->directory.count; ++i) {
                            Prog_Entry *old = &state->directory.entries[i];
                            if (old->measured) MapsPut(&state->frameArena, totals, old->file.name, old);
                        }
                    }
                    // A name to select applies in another folder too, as Go To's Ctrl+Enter shows an item in its own, though only in its panel.
                    b32 picking = state->selectPanel == Prog__PanelId(state);
                    String pick = picking ? StrMake((const char *)state->selectText, state->selectLength) : (String){0};
                    u64 created = 0, pickRow = UINT64_MAX;
                    b32 renameStillThere = false;
                    String renameFrom = StrMake((const char *)state->renameFrom, state->renameFromLength);
                    state->hasFocus = state->hasAnchor = false;
                    state->selectedCount = 0;
                    for (u64 i = 0; i < result->count; ++i) {
                        Prog_Entry *entry = &result->entries[i];
                        // Each lookup hashes the name, which a big tree has millions of, so empty maps are not asked.
                        entry->selected = selected.header.count && MapsGet(selected, b32, entry->file.name);
                        state->selectedCount += entry->selected != 0;
                        if (samePath && StrIsEqual(focus, entry->file.name)) { state->hasFocus = true; state->focusedRow = i; }
                        if (samePath && StrIsEqual(anchor, entry->file.name)) { state->hasAnchor = true; state->anchorRow = i; }
                        if (renameCreated && !(known.header.count && MapsGet(known, b32, entry->file.name)) && ++created == 1) pickRow = i;
                        if (pick.length && StrIsEqual(pick, entry->file.name)) pickRow = i;
                        renameStillThere |= samePath && StrIsEqual(renameFrom, entry->file.name);
                        Prog_Entry **old = totals.header.count ? MapsGetPtrNull(totals, entry->file.name) : NULL;
                        if (old && (*old)->file.kind == entry->file.kind && (*old)->file.modifiedTimeUnix == entry->file.modifiedTimeUnix) {
                            entry->measured = true;
                            entry->folders = (*old)->folders;
                            entry->files = (*old)->files;
                            entry->bytes = (*old)->bytes;
                        } else if (!samePath && entry->file.kind == P_FileKind_Directory && !entry->measured && state->sizes.header.count) {
                            P_DirectoryTotals *known = MapsGetPtrNull(state->sizes, Prog_JoinPath(&state->frameArena, result->path, entry->file.name));
                            if (known) {
                                entry->measured = entry->remeasure = true;
                                entry->folders = known->folders;
                                entry->files = known->files;
                                entry->bytes = known->bytes;
                            }
                        }
                    }
                    // The focused item gone, deleted or moved away, the one that took its place has the focus, so that the view stays where it is
                    // rather than going back to the top for the first row.
                    if (samePath && focus.length && !state->hasFocus && result->count) {
                        state->hasFocus = true;
                        state->focusedRow = Min(oldFocusedRow, result->count - 1);
                        if (!state->hasAnchor) state->hasAnchor = true, state->anchorRow = state->focusedRow;
                    }
                    if (renameCreated && created != 1 && !pick.length) pickRow = UINT64_MAX;
                    // The filter resets in another folder unless pinned, though not on a tab's first listing, and gives way to an item that was just created or renamed.
                    if ((!samePath && state->directory.path.length && !state->filterSticky) || (pickRow < result->count && Prog_EntryScore(result->entries[pickRow].file.name, Prog_ShownFilter(state, &state->frameArena), NULL) <= 0)) {
                        Prog_ClearFilter(state);
                    }
                    // So do the types shown, which the Types popup set for this folder's.
                    if (!samePath && state->directory.path.length && !state->filterSticky) state->types.length = 0;
                    b32 renamePicked = (renameCreated && created == 1 && !pick.length && state->createdRenames) || (state->selectRename && pick.length && pickRow < result->count);
                    if (picking) state->selectRename = false, state->selectLength = 0;
                    if (created) state->renameCreatedUntil = 0;
                    // The rename is in the active panel, so another's listing, as the inspector's of the folder being renamed, leaves it.
                    if (!renameStillThere && state->currentPanel == state->activePanel) state->renaming = false;
                    if (pickRow < result->count) {
                        for (u64 i = 0; i < result->count; ++i) result->entries[i].selected = i == pickRow;
                        state->selectedCount = 1;
                        state->hasFocus = state->hasAnchor = true;
                        state->focusedRow = state->anchorRow = pickRow;
                        state->revealFocus = !state->pickScrollSet;
                    }
                    // A moved tab's selection, or what was pasted or put back, all of it, by name. A listing of the same folder that holds none
                    // of them, as one asked for before they came may, leaves them to the next.
                    if (state->pickNames.header.count) {
                        struct { MapHeader header; struct { String key; b32 value; } *v; } picked = {0};
                        for (u64 i = 0; i < state->pickNames.header.count; ++i) MapsPut(&state->frameArena, picked, state->pickNames.v[i], true);
                        u64 held = 0;
                        for (u64 i = 0; i < result->count; ++i) held += MapsGet(picked, b32, result->entries[i].file.name) != 0;
                        if (held || !samePath) {
                            state->selectedCount = 0;
                            u64 first = UINT64_MAX;
                            for (u64 i = 0; i < result->count; ++i) {
                                result->entries[i].selected = MapsGet(picked, b32, result->entries[i].file.name);
                                state->selectedCount += result->entries[i].selected != 0;
                                if (result->entries[i].selected && first == UINT64_MAX) first = i;
                            }
                            // The keyboard goes with them, unless a single pick took it.
                            if (first != UINT64_MAX && pickRow >= result->count) {
                                state->hasFocus = state->hasAnchor = true;
                                state->focusedRow = state->anchorRow = first;
                                state->revealFocus = true;
                            }
                            ArenaClear(&state->pickArena);
                            state->pickNames = (ArrayStr){0};
                        }
                    }
                    // Another folder's repository is looked for at once, as after switching to a tab of another folder, since the panel's tabs
                    // share one status; the same folder's, listed again, now and then, for commits made meanwhile.
                    b32 sameGit = StrIsEqual(state->git.folder, result->path);
                    if (!sameGit || PlatformNowMicroseconds() - state->gitTime > Millions(3)) {
                        if (!sameGit) state->git = (Prog_GitStatus){ .ahead = -1, .behind = -1 };
                        Prog_RequestGitStatus(state, result->path);
                    }
                    // Its repositories at once for another folder, as after switching to a tab of another folder, since the panel's tabs share
                    // them; for the same one listed again, every half minute at most.
                    b32 lookForRepos = !StrIsEqual(state->reposPath, result->path) || PlatformNowMicroseconds() - state->reposTime > Millions(30);
                    // The folder a panel starts on is not one opened, nor one gone back or forward to, or up to on the way somewhere.
                    if (!samePath) {
                        state->resetScroll = true;
                        Prog__DecayRecents(state, result->path, state->directory.path);
                        if (state->directory.path.length && input->addHistory && !input->passing) Prog__AddRecent(state, result->path, false, result->hidden);
                    }
                    Prog__NoteFolders(state, result->path, result->entries, result->count);
                    if (input->addHistory && (!state->history.header.count || !StrIsEqual(state->history.v[state->historyAt], result->path))) {
                        if (state->history.header.count) state->history.header.count = state->historyAt + 1;
                        ArrayPush(&state->historyArena, state->history, StrCopy(&state->historyArena, result->path));
                        state->historyAt = state->history.header.count - 1;
                    } else if (!input->addHistory && state->history.header.count) {
                        state->historyAt = input->historyAt;
                        // A folder gone, listed as the one above it, is that one in the history too.
                        if (state->historyAt < state->history.header.count && !StrIsEqual(result->path, input->path)) {
                            state->history.v[state->historyAt] = StrCopy(&state->historyArena, result->path);
                        }
                    }
                    // The menu's rows index the listing being replaced; Lantern's own menus have none.
                    if (!state->menuCommands) Prog_CloseMenu(state);
                    ArenaRelease(&state->directoryArena);
                    state->directoryArena = job->arena;
                    state->directory = *result;
                    // What a tree unfolded with all inside it stays unfolded, the request taken once a listing has done it.
                    Prog__SetList(&state->treeAllArena, &state->treeAll, NULL, 0);
                    if (result->treeAdded.header.count) {
                        Scratch scratch = GetScratch();
                        String *open = ArenaPushArray(scratch.arena, state->treeOpen.header.count + result->treeAdded.header.count, String);
                        struct { MapHeader header; struct { String key; b32 value; } *v; } known = {0};
                        u64 openCount = 0;
                        for (u64 i = 0; i < state->treeOpen.header.count; ++i) {
                            open[openCount++] = StrCopy(scratch.arena, state->treeOpen.v[i]);
                            MapsPut(scratch.arena, known, open[openCount - 1], true);
                        }
                        for (u64 i = 0; i < result->treeAdded.header.count; ++i) if (!MapsGet(known, b32, result->treeAdded.v[i])) open[openCount++] = result->treeAdded.v[i];
                        Prog__SetList(&state->treeArena, &state->treeOpen, open, openCount);
                        ReleaseScratch(scratch);
                    }
                    if (result->archive && result->locked) {
                        String archive = {0}, inner = {0};
                        if (Prog_InArchive(result->path, &archive, &inner)) Prog_AskArchivePassword(state, archive);
                    }
                    if (lookForRepos) Prog_RequestRepos(state);
                    job->arena = (Arena){0};
                    ++state->listing;
                    Prog_ApplyFilter(state, false);
                    Prog__SortByTotals(state);
                    // The drive index learns of what changed in a folder shown.
                    if (!result->archive) Prog_IndexRefresh(state, result->path);
                    Prog__TreeListed(state);
                    // The listing a tree's folder unfolded for eases from the rows there were; one that folded up is done with any listing.
                    // One that comes while a folder's rows are still easing shut, from a watch, goes on easing in it, the rows after the
                    // folder rising from where they are into their places.
                    if (state->treeEaseFolding && state->treeEasePanel == Prog__PanelId(state)) {
                        state->treeEaseFolding = state->treeEasePending = false;
                        String name = StrMake((const char *)state->treeEaseName, state->treeEaseNameLength);
                        u64 at = UINT64_MAX;
                        for (u64 v = 0; v < state->viewCount && at == UINT64_MAX; ++v) if (StrIsEqual(state->directory.entries[state->view[v]].file.name, name)) at = v;
                        if (at == UINT64_MAX || state->treeEaseRelisted) state->treeEaseStart = 0;
                        else state->treeEaseRow = at;
                    } else if (state->treeEasePending && state->treeEasePanel == Prog__PanelId(state)) {
                        state->treeEasePending = false;
                        String name = StrMake((const char *)state->treeEaseName, state->treeEaseNameLength);
                        u64 rows = state->viewCount > state->treeEaseBefore ? state->viewCount - state->treeEaseBefore : state->treeEaseBefore - state->viewCount;
                        for (u64 v = 0; v < state->viewCount && rows; ++v) {
                            if (!StrIsEqual(state->directory.entries[state->view[v]].file.name, name)) continue;
                            state->treeEaseRow = v;
                            state->treeEaseRows = rows;
                            state->treeEaseStart = PlatformNowMicroseconds();
                            break;
                        }
                    }
                    // A walk under way in this folder carries on; refreshes would otherwise restart it forever.
                    if (!samePath && state->measureJob) {
                        P_RequestCancel(&state->measureJob->cancelToken);
                        state->measureJob = NULL;
                    }
                    Prog__MeasureFolders(state);
                    // ponytail: changes between enumerating and starting the watch are missed; start it before the listing if that shows.
                    if (!samePath || !state->watch.native) {
                        P_DirectoryWatchStart(&state->watch, Prog__WatchedFolder(state), state->jobs.wake, state->jobs.wakeUser);
                        state->watchDirty = false;
                    }
                    if (state->directory.tree || state->treeWatches.count) Prog__StartTreeWatches(state);
                    if (renamePicked) Prog_BeginRename(state, pickRow);
                    Prog__WarmUp(state);
                }
            }
        }
        Prog__ReleaseJob(job);
    }
    // Once a fetch or a pull is done, whether the panel it was for is still open or not, the panels in its repository ask their status again,
    // to show what came, and another panel's repository is fetched in turn, as none was while it went on.
    for (u32 panel = 0; (fetched || pulled) && panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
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
        if (shows) Prog__NextRepoStatus(state);
        if (!state->git.branch.length) continue;
        u64 root = MapHashBytes(state->git.root.value, state->git.root.length);
        if (root == fetched || root == pulled) Prog_RequestGitStatus(state, state->directory.path);
        else if (state->git.behind >= 0) Prog__FetchGit(state, state->git.root);
    }
    // The shown folders' own repositories go first; the Git columns' after, and as git.fetch is turned on.
    b32 turnedOn = state->gitFetch && !state->gitFetchWas;
    state->gitFetchWas = state->gitFetch;
    for (u32 panel = 0; turnedOn && panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
        if (state->git.branch.length && state->git.behind >= 0) Prog__FetchGit(state, state->git.root);
        state->reposFetchNext = 0;
    }
    for (u32 panel = 0; (fetched || pulled || turnedOn) && panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
        Prog__NextRepoFetch(state);
    }
    Prog__UsePanel(state, state->activePanel);
    Prog__PollTorrentProgress(state);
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
