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
    Prog_IndexTick(state, now);
    changed |= Prog_ServersTick(state, now);
    changed |= Prog_OpenedTick(state, now);
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) {
        if (job->type) {
            changed |= Prog__TakeJob(state, job);
            continue;
        }
        Prog_JobInput *input = job->input;
        // Results about a panel's folder go to that panel, and are dropped once it is closed.
        b32 windowWide = input->kind == Prog_JobKind_TorrentProgress || input->kind == Prog_JobKind_Icons || input->kind == Prog_JobKind_Places || input->kind == Prog_JobKind_SidebarTree || input->kind == Prog_JobKind_Save || input->kind == Prog_JobKind_LongPaths ||
                         (input->kind == Prog_JobKind_FilesList && !input->miller) || input->kind == Prog_JobKind_Fonts;
        u32 owner = windowWide || !input->panel ? state->activePanel : Prog_PanelIndex(state, input->panel);
        // What the window keeps of a job, a transfer card, the pull button or the fetch under way, lets go of it first.
        // One whose panel is closed then leaves none of them behind.
        for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->transfers[i].job == job) state->transfers[i].job = NULL;
        if (state->torrentProgressJob == job) state->torrentProgressJob = NULL;
        if (owner == UINT32_MAX) {
            P_JobRelease(job);
            continue;
        }
        Prog_UsePanel(state, owner);
        if (input->kind == Prog_JobKind_Icons) {
            Prog__TakeIcons(state, job);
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
    Prog_GitTick(state, now);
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
